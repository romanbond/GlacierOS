"""Install small Glacier status symbols under the icon names requested by Plasma."""

from pathlib import Path
from shutil import copyfile

theme = Path.home() / ".local/share/icons/Glacier"
status = theme / "scalable/status"
status.mkdir(exist_ok=True, parents=True)
copyfile("themes/icons/index.theme", theme / "index.theme")
copyfile("themes/icons/menu/launcher.svg", theme / "scalable/apps/glacier-launcher.svg")
bar = Path.home() / ".local/share/plasma/plasmoids/org.glacier.menubar/contents/ui"
apple = Path("themes/icons/menu/apple.svg").read_text()
(bar / "apple.svg").write_text(apple)
(bar / "apple-active.svg").write_text(apple.replace("#191919", "#ffffff"))
copyfile(
    "themes/icons/menu/search.svg",
    Path.home() / ".local/share/plasma/plasmoids/org.glacier.spotlight/contents/ui/search.svg",
)


def symbol(name, body):
    svg = (
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 22 22"><g fill="#1a1a1a">{body}</g></svg>'
    )
    for suffix in ("", "-symbolic"):
        (status / (name + suffix + ".svg")).write_text(svg)


for n, level in enumerate(("muted", "low", "medium", "high")):
    body = '<path d="M1.5 8h3l5-4v14l-5-4h-3z"/>'
    for i in range(n):
        x, h = 11.4 + 2.5 * i, 2.7 + 2 * i
        body += f'<path fill="none" stroke="#1a1a1a" stroke-width="1.7" d="M{x} {11-h}q{h} {h} 0 {h*2}"/>'
    symbol("audio-volume-" + level, body)

for n, level in enumerate(("none", "weak", "ok", "good", "excellent")):
    rings = ""
    for i in reversed(range(4)):
        r = 3.9 + i * 3.6
        x = r * 0.7071
        inner = r - 2.7 if i else 0
        y = inner * 0.7071
        fill = "#191919" if n > i else "#a1a1a1"
        rings += f'<path fill="{fill}" d="M{11-x} {18-x}a{r} {r} 0 0 1 {2*x} 0L{11+y} {18-y}a{inner} {inner} 0 0 0 -{2*y} 0Z"/>'
    symbol("network-wireless-signal-" + level, rings)
    symbol("network-wireless-connected-" + ("00" if not n else str(25 * n)), rings)

# A wired link has its own glyph. Do not show Wi-Fi bars on an Ethernet-only VM.
symbol(
    "network-wired-activated",
    '<path d="M6 4h2v4H6l-3 3 3 3h2v4H6l-6-7zm10 0h-2v4h2l3 3-3 3h-2v4h2l6-7z"/><path d="M6 10h10v2H6z"/>',
)
symbol(
    "klipper",
    '<path fill-rule="evenodd" d="M4 4h3v2H6v12h10V6h-1V4h3v16H4zm4-1h1a2 2 0 0 1 4 0h1v4H8zm0 6h6v1H8zm0 3h6v1H8zm0 3h4v1H8z"/>',
)

# Keep stock vector fallbacks for machines without the user's private icons.
import json

private = Path.home() / ".local/share/glacier-private/icons"
names = dict(
    store="appStore", booth="PhotoBooth",
    files="FinderIcon",
    browser="Safari",
    mail="Mail",
    music="iTunes",
    viewer="Preview",
    editor="Edit",
    terminal="Terminal",
    calculator="Calculator",
    monitor="ActivityMonitor",
    backup="Time Machine",
    preferences="PrefApp",
    dashboard="Dashboard",
    downloads="DownloadsFolder",
    trash="TrashIcon",
    fulltrash="FullTrashIcon",
)
mapping = {}
for key, name in names.items():
    source = private / (name + ".png")
    if not source.is_file():
        continue
    with source.open("rb") as f:
        if f.read(8) != b"\x89PNG\r\n\x1a\n":
            raise ValueError(name)
    mapping[{"terminal": "org.kde.konsole", "store": "org.kde.discover"}.get(key, "org.glacier." + key)] = source.as_uri()
    destination = theme / "private/apps" / ("glacier-" + key + ".png")
    destination.parent.mkdir(parents=True, exist_ok=True)
    copyfile(source, destination)
    destination.chmod(0o600)
dock = Path.home() / ".local/share/plasma/plasmoids/org.glacier.dock/contents/ui"
(dock / "Artwork.js").write_text("var images = " + json.dumps(mapping) + "\n")
print(len(mapping), "private icons available")
