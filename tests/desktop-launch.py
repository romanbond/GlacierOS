"""Launch real desktop entries. Ask KWin to close only tagged test windows."""
from pathlib import Path
import os
import secrets
import subprocess
import sys
import tempfile
import time
import dbus
import dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import Gio, GLib

DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
name = "org.glacier.DesktopCheck"
scripting = dbus.Interface(bus.get_object("org.kde.KWin", "/Scripting"), "org.kde.kwin.Scripting")
apps = Path.home() / ".local/share/applications"
evidence = Path.home() / "evidence/refinement"
evidence.mkdir(exist_ok=True, parents=True)
tag = "GLACIER_WINDOW_CHECK"
script = """
workspace.windowAdded.connect(function(w) {
    if (!w.normalWindow) return;
    callDBus("org.glacier.DesktopCheck","/Check","org.glacier.DesktopCheck","Report",
             String(w.pid),String(w.resourceClass),function(ok) {
                 if (ok && w && w.closeable) w.closeWindow();
             });
});
"""


class Observer(dbus.service.Object):
    token = ""
    pid = None

    @dbus.service.method(name, in_signature="ss", out_signature="b")
    def Report(self, pid, resource):
        proc = Path("/proc") / str(int(pid))
        try:
            env = (proc / "environ").read_bytes().split(b"\0")
        except OSError:
            return False
        if not self.token or f"{tag}={self.token}".encode() not in env:
            return False
        self.pid = proc
        self.resource = str(resource)
        self.elapsed = round((time.monotonic() - self.start) * 1000)
        if self.app in ("preferences", "monitor", "backup"):
            time.sleep(0.7)
            subprocess.run(["spectacle", "-b", "-n", "-f", "-o", evidence / (self.app + ".png")],
                           check=True, timeout=10)
        return True


def wait(check, timeout=15):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        GLib.MainContext.default().iteration(False)
        if check():
            return
        time.sleep(.01)
    raise TimeoutError(observer.app)


def launch(app, root):
    observer.pid = None
    observer.token = secrets.token_hex(16)
    observer.app = app
    path = apps / (("org.kde.konsole" if app == "terminal" else "org.glacier." + app) + ".desktop")
    entry = Gio.DesktopAppInfo.new_from_filename(str(path))
    context = Gio.AppLaunchContext()
    context.setenv(tag, observer.token)
    context.setenv("XDG_DATA_HOME", str(root / "data"))
    context.setenv("XDG_DATA_DIRS", str(apps.parent) + ":/usr/local/share:/usr/share")
    context.setenv("XDG_CACHE_HOME", str(root / "cache"))
    files = []
    if app in ("editor", "viewer", "files", "browser"):
        test = {"editor": "test.txt", "viewer": "test.png", "browser": "test.html", "files": "."}
        files = [Gio.File.new_for_path(str(root / test[app]))]
    observer.start = time.monotonic()
    assert entry.launch(files, context)
    wait(lambda: observer.pid)
    print(app, observer.resource, observer.elapsed, "ms to KWin window", flush=True)
    def exited():
        try:
            return (observer.pid / "stat").read_text().split(") ")[-1].startswith("Z")
        except FileNotFoundError:
            return True
    wait(exited)
    assert observer.resource == path.stem, (app, observer.resource)
    observer.token = ""


if subprocess.check_output(["qdbus6", "org.freedesktop.ScreenSaver", "/ScreenSaver", "GetActive"]).strip() != b"false":
    sys.exit("Use an unlocked test session")
owner = dbus.service.BusName(name, bus, do_not_queue=True)
observer = Observer(owner, "/Check")
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    (root / "test.txt").write_text("Glacier desktop entry test")
    (root / "test.html").write_text("<title>Glacier desktop entry test</title>")
    import gi
    gi.require_version("GdkPixbuf", "2.0")
    from gi.repository import GdkPixbuf
    sample = GdkPixbuf.Pixbuf.new(GdkPixbuf.Colorspace.RGB, False, 8, 128, 128)
    sample.fill(0x2369BFFF)
    sample.savev(str(root / "test.png"), "png", [], [])
    path = root / "observe.js"
    path.write_text(script)
    ident = scripting.loadScript(str(path), name, signature="ss")
    assert ident >= 0
    try:
        dbus.Interface(bus.get_object("org.kde.KWin", f"/Scripting/Script{ident}"), "org.kde.kwin.Script").run()
        time.sleep(.3)
        for app in sys.argv[1:] or "preferences files editor viewer calculator terminal calendar contacts mail music photos monitor disks backup browser".split():
            launch(app, root)
    finally:
        scripting.unloadScript(name)
