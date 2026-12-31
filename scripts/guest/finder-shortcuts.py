"""Create launchers once on the empty development desktop. Never replace a user file."""

from pathlib import Path
from shutil import copyfile

home = Path.home()
state = home / ".local/state/glacier/before-finder"
desktop = home / "Desktop"
icons = home / ".local/share/glacier-private/icons"
icons.mkdir(parents=True, exist_ok=True)
copyfile("applications/core/icons/glacier-hd.svg", icons / "GlacierHD.svg")
if (state / "shortcuts").exists() or any(f.name != ".directory" for f in desktop.iterdir()):
    raise SystemExit()
for name, file, command, icon in [
    ("Glacier HD", "GlacierHD", "glacier-core files /", "GlacierHD.svg"),
    ("Time Machine", "TimeMachine", "glacier-suite backup", "GenericTimeMachineDiskIcon.png"),
]:
    target = desktop / (file + ".desktop")
    artwork = icons / icon
    with target.open("x") as out:
        out.write(f"[Desktop Entry]\nType=Application\nName={name}\nIcon={artwork if artwork.exists() else 'glacier-backup'}\n"
                  f"Exec={home}/.local/bin/{command}\nTerminal=false\n")
    target.chmod(0o700)
(state / "shortcuts").write_text("GlacierHD.desktop\nTimeMachine.desktop\n")
