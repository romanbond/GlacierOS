"""Install the classic Dock once. Keep subsequent user changes to the launcher order."""

from pathlib import Path
from shutil import copy2
import re

home = Path.home()
share = home / ".local/share"
state = home / ".local/state/glacier/before-terminal"
layout = home / ".config/plasma-org.kde.plasma.desktop-appletsrc"
icons = share / "plasma/plasmoids/org.glacier.dock/contents/ui"
for key, name, cmd, icon in [
    ("dashboard", "Dashboard", "/usr/bin/qdbus6 org.glacier.Shell /Shell Dashboard", icons / "dashboard.svg"),
    ("booth", "Photo Booth", f"/usr/bin/python3 -Es {share}/glacier-terminal/booth.py", "camera-photo"),
]:
    private = share / f"icons/Glacier/private/apps/glacier-{key}.png"
    (share / f"applications/org.glacier.{key}.desktop").write_text(
        f"[Desktop Entry]\nType=Application\nName={name}\nExec={cmd}\nIcon={private if private.is_file() else icon}\n"
        "Terminal=false\nStartupNotify=false\nCategories=Utility;\n"
    )

names = "files store dashboard mail browser chat contacts calendar viewer music booth backup preferences"
ids = {"store": "org.kde.discover", "chat": "im.kaidan.kaidan"}
pins = ",".join("applications:" + ids.get(k, "org.glacier." + k) + ".desktop" for k in names.split())
if not (state / "pins-installed").exists():
    original = layout.read_text()
    sections = re.findall(r"^\[([^\n]+)\]\n([^\[]*)", original, flags=re.M)
    dock, = [section for section, body in sections if "plugin=org.glacier.dock" in body.splitlines()]
    section = "[" + dock + "][Configuration][General]\n"
    before, block = original.split(section)
    body, sep, after = block.partition("\n[")
    updated, count = re.subn("^pins=.*$", "pins=" + pins, body, flags=re.M)
    if count != 1:
        raise RuntimeError("Expected one existing Glacier Dock launcher list")
    if not (state / layout.name).exists():
        copy2(layout, state)
    temp = layout.with_suffix(".glacier-next")
    temp.write_text(before + section + updated + sep + after)
    temp.chmod(layout.stat().st_mode)
    temp.replace(layout)
    (state / "pins-installed").write_text(pins + "\n")
