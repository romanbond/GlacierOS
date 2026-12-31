"""Register Glacier handlers and migrate only the original four dock pins."""
from configparser import RawConfigParser
from pathlib import Path
from shutil import copyfile

home = Path.home()
config = home / ".config"
share = home / ".local/share"
apps = share / "applications"
assets = Path("applications/core")
theme = share / "icons/Glacier/scalable/apps"
archive = home / ".local/state/glacier/before-core"
archive.mkdir(parents=True, exist_ok=True)


def read(path):
    cfg = RawConfigParser(strict=False, delimiters=("=",))
    cfg.optionxform = str
    if path.exists():
        if not (archive / path.name).exists():
            copyfile(path, archive / path.name)
        cfg.read(path)
    return cfg


def write(cfg, path):
    tmp = path.with_suffix(".core-tmp")
    with tmp.open("w") as f:
        cfg.write(f, space_around_delimiters=False)
    tmp.chmod(0o600)
    tmp.replace(path)


types = {
    "files": ["inode/directory"],
    "editor": ["text/plain"],
    "viewer": ["application/pdf", "image/png", "image/jpeg", "image/bmp", "image/gif"],
}
icons = {"files": "folder", "preferences": "preferences-system", "terminal": "utilities-terminal"}
titles = {"files": "Finder", "viewer": "Preview", "editor": "Text Editor",
          "terminal": "Terminal", "calculator": "Calculator", "preferences": "System Preferences"}
mime = read(config / "mimeapps.list")
if not mime.has_section("Default Applications"):
    mime.add_section("Default Applications")
pins = []
for key, title in titles.items():
    name = f"org.glacier.{key}.desktop"
    if key == "terminal":
        name = "org.kde.konsole.desktop"
    pins.append("applications:" + name)
    icon = "glacier-" + key
    original = Path("themes/icons", icons[key] + ".svg") if key in icons else assets / "icons" / (icon + ".svg")
    for dest in (theme, share / "icons/hicolor/scalable/apps"):
        dest.mkdir(parents=True, exist_ok=True)
        copyfile(original, dest / (icon + ".svg"))
    command = f"{home}/.local/bin/glacier-core {key}"
    if key == "terminal":
        command = f"{home}/.local/bin/glacier-terminal"
    if key in types:
        command += " %f"
    entry = f"[Desktop Entry]\nType=Application\nName={title}\nExec={command}\nIcon={icon}\nTerminal=false\nCategories=Utility;\n"
    if key == "terminal":
        entry += "StartupWMClass=konsole\nX-KDE-AuthorizeAction=shell_access\nX-KDE-Shortcuts=Ctrl+Alt+T\n"
        if (apps / name).exists() and command not in (apps / name).read_text():
            continue
    if key in types:
        entry += "MimeType=" + ";".join(types[key]) + ";\n"
        for kind in types[key]:
            mime["Default Applications"].setdefault(kind, name)
    (apps / name).write_text(entry)
write(mime, config / "mimeapps.list")

path = config / "plasma-org.kde.plasma.desktop-appletsrc"
layout = read(path)
dock = [s for s in layout if layout[s].get("plugin") == "org.glacier.dock"]
if len(dock) != 1:
    raise RuntimeError("Expected the Phase 4 dock")
group = dock[0] + "][Configuration][General"
if not layout.has_section(group):
    layout.add_section(group)
old = layout[group].get("pins", "")
if not old or old == "applications:org.kde.dolphin.desktop,applications:org.kde.konsole.desktop,applications:org.glacier.gallery.desktop,applications:systemsettings.desktop":
    layout[group]["pins"] = ",".join(pins + ["applications:org.glacier.gallery.desktop"])
    write(layout, path)
