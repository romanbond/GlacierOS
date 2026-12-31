"""Verify the installed Dock defaults independently of any later user pin edits."""

from pathlib import Path
from gi.repository import Gio

home = Path.home()
state = home / ".local/state/glacier/before-terminal"
pinned = (state / "pins-installed").read_text().strip().split(",")
names = "files store dashboard mail browser chat contacts calendar viewer music booth backup preferences"
special = {"store": "org.kde.discover", "chat": "im.kaidan.kaidan"}
for key, pin in zip(names.split(), pinned, strict=True):
    desktop = special.get(key, "org.glacier." + key) + ".desktop"
    assert pin == "applications:" + desktop, pin
    app = Gio.DesktopAppInfo.new(desktop)
    assert app and app.get_executable(), desktop

dock = home / ".local/share/plasma/plasmoids/org.glacier.dock/contents/ui"
for name in ["book.svg", "chat.svg", "date.svg", "documents.svg", "Tile.qml", "main.qml"]:
    assert (dock / name).read_bytes() == (Path("desktop/dock/contents/ui") / name).read_bytes()
assert (home / ".local/share/glacier-terminal/bashrc").is_file()
print("Verified all 13 Dock entries, local Dock artwork and Terminal resources")
