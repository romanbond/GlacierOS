"""Upgrade the known two-panel layout while plasmashell is stopped."""
import configparser
import re
from pathlib import Path
from xml.etree import ElementTree as ET

home = Path.home()
base = home / ".config"
applets = base / "plasma-org.kde.plasma.desktop-appletsrc"
views = base / "plasmashellrc"

def load(path):
    cfg = configparser.RawConfigParser(strict=False, delimiters=("=",))
    cfg.optionxform = str
    cfg.read(path)
    return cfg

def save(cfg, path):
    temp = path.with_suffix(".glacier-tmp")
    with temp.open("w") as f:
        cfg.write(f,space_around_delimiters=False)
    temp.chmod(0o600)
    temp.replace(path)

layout, panels = load(applets), load(views)
numbers = [int(i) for k in layout for i in re.findall(r"\[(\d+)\]",k+"]")]
items = {}
for section in layout:
    match = re.fullmatch(r"Containments\]\[(\d+)\]\[Applets\]\[(\d+)",section)
    if match and layout.get("Containments]["+match[1],"plugin") == "org.kde.panel":
        items[layout[section]["plugin"]] = match.groups()
next_id = max(numbers)+1
# Leave all existing applet identifiers unique across containments.
for plugin, (panel, ident) in list(items.items()):
    if not plugin.startswith("org.glacier."):
        continue
    if sum(other[1] == ident for other in items.values()) > 1:
        old = f"Containments][{panel}][Applets][{ident}"
        new = f"Containments][{panel}][Applets][{next_id}"
        for section in list(layout):
            if section == old or section.startswith(old+"]["):
                layout[new+section[len(old):]] = dict(layout[section])
                del layout[section]
        items[plugin] = (panel,str(next_id))
        next_id += 1
bar = items["org.kde.plasma.appmenu"][0]
dock = (items.get("org.glacier.dock") or items["org.kde.plasma.icontasks"])[0]
assert bar != dock
for name in ("icontasks","marginsseparator","trash","showdesktop"):
    info = items.get("org.kde.plasma."+name)
    if info and info[0] == (bar if name=="showdesktop" else dock):
        prefix = f"Containments][{info[0]}][Applets][{info[1]}"
        for section in list(layout):
            if section==prefix or section.startswith(prefix+"]["):
                del layout[section]
for name,panel in [("dock",dock),("menubar",bar),("spotlight",bar)]:
    key="org.glacier."+name
    if key not in items:
        items[key] = (panel,str(next_id))
        layout[f"Containments][{panel}][Applets][{next_id}"] = {"plugin":key}
        next_id += 1

if "org.kde.plasma.panelspacer" not in items:
    items["org.kde.plasma.panelspacer"]=(bar,str(next_id))
    layout[f"Containments][{bar}][Applets][{next_id}"]={"plugin":"org.kde.plasma.panelspacer"}

def key(name):
    return items["org."+("glacier." if name in ("dock","menubar","spotlight") else "kde.plasma.")+name][1]

def set_value(section,name,value):
    if section not in layout:
        layout.add_section(section)
    layout[section][name] = value

order = ["menubar","appmenu","panelspacer","kickoff","pager","systemtray","digitalclock","spotlight"]
set_value(f"Containments][{bar}][General","AppletOrder",";".join(map(key,order)))
set_value(f"Containments][{dock}][General","AppletOrder",key("dock"))
set_value(f"Containments][{bar}][Applets][{key('kickoff')}][Configuration][General","icon",str(home/".local/share/icons/Glacier/scalable/apps/glacier-launcher.svg"))
clock = f"Containments][{bar}][Applets][{key('digitalclock')}][Configuration][Appearance"
for setting,value in {"showDate":"true","dateFormat":"custom","customDateFormat":"ddd",
                      "dateDisplayFormat":"1","use24hFormat":"0"}.items():
    set_value(clock,setting,value)
group=f"PlasmaViews][Panel {dock}"
panels[group]["floating"]="0"
panels[group+"][Defaults"]["thickness"]="102"
panels[f"PlasmaViews][Panel {bar}][Defaults"]["thickness"]="22"
shortcuts=home/".local/state/glacier/before-finder/shortcuts"
if shortcuts.exists() and not shortcuts.with_suffix(".aligned").exists():
    for group in list(layout):
        if layout[group].get("plugin") == "org.kde.plasma.folder" and group.count("[")==1:
            for setting,value in {"arrangement":"1","alignment":"1","iconSize":"2","sortMode":"1","labelWidth":"1"}.items():
                set_value(group+"][General",setting,value)
save(layout,applets)
if shortcuts.exists():
    shortcuts.with_suffix(".aligned").touch()
save(panels,views)

# Plasma chooses the south prefix for the bottom edge. Keep the top edge silver.
theme=home/".local/share/plasma/desktoptheme/glacier"
ET.register_namespace("", "http://www.w3.org/2000/svg")
tree=ET.parse("themes/plasma/panel-background.svg")
svg=tree.getroot()
for rect in list(svg):
    name=rect.get("id","")
    if name and not name.startswith("hint"):
        attrs=dict(rect.attrib)
        attrs.update(id="south-"+name,fill="#ffffff",opacity="0.01",x=str(40+int(rect.get("x"))))
        ET.SubElement(svg,rect.tag,attrs)
for variant in ("widgets","solid/widgets","opaque/widgets","translucent/widgets"):
    tree.write(theme/variant/"panel-background.svg",encoding="utf-8")
