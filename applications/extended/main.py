#!/usr/bin/python3
"""Each desktop entry starts its own process and owns its own windows."""
import os
import sys
from pathlib import Path

APPS = {
    "browser": ("browser", "Browser"),
    "mail": ("mailbox_ui", "Mail"),
    "calendar": ("organizer", "Calendar"),
    "contacts": ("organizer", "Contacts"),
    "music": ("media", "Music"),
    "photos": ("media", "Photos"),
    "monitor": ("utilities", "Activity Monitor"),
    "disks": ("utilities", "Disk Utility"),
    "backup": ("backup", "Backup"),
}

if __name__ == "__main__":
    os.umask(0o077)
    mode = sys.argv[1]
    module, name = APPS[mode]
    if mode == "browser":
        from browser import run

        sys.exit(run(sys.argv[2:]))
    from PyQt6.QtWidgets import QApplication
    from PyQt6.QtGui import QIcon

    app = QApplication([sys.argv[0]])
    app.setApplicationName("glacier-" + mode)
    app.setApplicationDisplayName(name)
    app.setDesktopFileName("org.glacier." + mode)
    app.setWindowIcon(QIcon(str(Path(__file__).parent / "icons" / (mode + ".svg"))))
    window = getattr(__import__(module), name.replace(" ", ""))()
    window.show()
    if len(sys.argv) > 2:
        from PyQt6.QtCore import QUrl

        arg = sys.argv[2]
        window.open_path(QUrl(arg).toLocalFile() if arg.startswith("file:///") else arg)
    sys.exit(app.exec())
