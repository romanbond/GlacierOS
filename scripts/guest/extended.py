"""Install user launchers, retain explicit associations and upgrade the Phase 5 pins."""

import configparser
from pathlib import Path
from shutil import copyfile
import sys

sys.path.insert(0, str(Path("applications/extended").resolve()))
from main import APPS

home = Path.home()
share = home / ".local/share"
archive = home / ".local/state/glacier/before-extended"
archive.mkdir(parents=True, exist_ok=True)
layout = home / ".config/plasma-org.kde.plasma.desktop-appletsrc"
mime = home / ".config/mimeapps.list"
apps = share / "applications"
handlers = {
    "browser": ["x-scheme-handler/http", "x-scheme-handler/https", "text/html"],
    "mail": ["x-scheme-handler/mailto", "message/rfc822"],
    "calendar": ["text/calendar"],
    "contacts": ["text/vcard", "text/x-vcard"],
    "music": ["audio/mpeg", "audio/flac", "audio/x-wav", "audio/ogg", "audio/mp4", "audio/x-opus+ogg"],
}


def read(path):
    if not (archive / path.name).exists():
        copyfile(path, archive / path.name)
    cfg = configparser.RawConfigParser(strict=False, delimiters=("=",))
    cfg.optionxform = str
    cfg.read(path)
    return cfg


def save(cfg, path):
    tmp = path.with_suffix(".extended-tmp")
    with tmp.open("w") as f:
        cfg.write(f, space_around_delimiters=False)
    tmp.chmod(0o600)
    tmp.replace(path)


types = read(mime)
categories = [
    "Network;WebBrowser",
    "Network;Email",
    "Office;Calendar",
    "Office;ContactManagement",
    "AudioVideo;Audio;Player",
    "Graphics;Photography",
    "System;Monitor",
    "System;Filesystem",
    "Utility;Archiving",
]
for (key, (_, name)), category in zip(APPS.items(), categories):
    ident = "org.glacier." + key
    desktop = ident + ".desktop"
    for theme in ["Glacier", "hicolor"]:
        dest = share / "icons" / theme / "scalable/apps"
        dest.mkdir(parents=True, exist_ok=True)
        copyfile(Path("applications/extended/icons", key + ".svg"), dest / f"glacier-{key}.svg")
    command = f"{home}/.local/bin/glacier-suite {key}"
    if key in handlers:
        command += " %u" if key in ["browser", "mail"] else " %f"
    entry = f"[Desktop Entry]\nType=Application\nName={name}\nIcon=glacier-{key}\nExec={command}\nTerminal=false\nCategories={category};\nStartupWMClass={ident}\n"
    if key in handlers:
        entry += "MimeType=" + ";".join(handlers[key]) + ";\n"
        for kind in handlers[key]:
            types["Default Applications"].setdefault(kind, desktop)
    (apps / desktop).write_text(entry)
save(types, mime)
panels = read(layout)
dock = [s for s in panels if panels[s].get("plugin") == "org.glacier.dock"]
if len(dock) != 1:
    raise RuntimeError("Expected one Glacier Dock")
pins = panels[dock[0] + "][Configuration][General"]


def launchers(names):
    return ",".join(
        "applications:org." + ("kde.konsole" if n == "terminal" else "glacier." + n) + ".desktop"
        for n in names.split()
    )


if pins.get("pins") == launchers("files viewer editor terminal calculator preferences gallery"):
    pins["pins"] = launchers(
        "files browser mail contacts calendar music photos viewer editor terminal calculator monitor disks backup preferences gallery"
    )
    save(panels, layout)
