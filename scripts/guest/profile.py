"""Provision a VM AC profile once. Preserve any existing user profile."""
from pathlib import Path
import os
import stat

PROFILE = b"""[AC][Display]
TurnOffDisplayWhenIdle=true
TurnOffDisplayIdleTimeoutSec=600
TurnOffDisplayIdleTimeoutWhenLockedSec=60

[AC][SuspendAndShutdown]
AutoSuspendAction=0
"""


def configure(home):
    profile = home / ".config/powerdevilrc"
    if not profile.is_symlink() and not profile.exists():
        with profile.open("xb") as out:
            out.write(PROFILE)
    # SQLite's C library can create a world-readable file inside its private directory.
    data = home / ".local/share/glacier-suite"
    if data.is_symlink():
        raise RuntimeError("Unexpected suite directory link")
    data.mkdir(mode=0o700, exist_ok=True)
    data.chmod(0o700)
    for name in ("library.sqlite", "cookies.sqlite", "bookmarks.json"):
        path = data / name
        if path.is_symlink():
            raise RuntimeError("Unexpected suite file link")
        if path.exists():
            info = path.stat()
            if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1 or info.st_uid != os.getuid():
                raise RuntimeError("Unexpected suite file")
            path.chmod(0o600)


if __name__ == "__main__":
    configure(Path.home())
