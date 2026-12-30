"""Use WebKit in the real Wayland session and navigate only local test pages."""

import tempfile, sys, os
from pathlib import Path
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from threading import Thread

sys.path.insert(0, str(Path.home() / ".local/lib/glacier-suite"))
sandbox = tempfile.TemporaryDirectory()
root = Path(sandbox.name)
os.environ.update(
    XDG_DATA_HOME=str(root / "data"),
    XDG_CACHE_HOME=str(root / "cache"),
    XDG_CONFIG_HOME=str(root / "config"),
)
from browser import Browser, Gtk, Gio, GLib, WebKit2, BOOKS

page = root / "local.html"
page.write_text("<title>Glacier Test</title><p>Local browser test</p>")
app = Gtk.Application(application_id="org.glacier.browser.test", flags=Gio.ApplicationFlags.NON_UNIQUE)
app.register()
w = Browser(app)
view = w.tab(page.as_uri())
w.show_all()


def wait(check):
    import time

    end = time.monotonic() + 12
    while time.monotonic() < end:
        GLib.MainContext.default().iteration(False)
        if check():
            return
        time.sleep(0.01)
    raise AssertionError(view.get_title())


wait(lambda: view.get_title() == "Glacier Test")
assert w.context.get_sandbox_enabled()
assert w.address.get_accessible().get_name() == "Address"
assert w.back.get_accessible().get_name() == "Back"
w.bookmark()
assert "Glacier Test" in BOOKS.read_text()


class Page(BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200)
        self.send_header("Content-Type", "text/html")
        self.end_headers()
        self.wfile.write(b"<title>Glacier Loopback</title>")


with ThreadingHTTPServer(("127.0.0.1", 0), Page) as server:
    Thread(target=server.serve_forever, daemon=True).start()
    w.address.set_text(f"http://127.0.0.1:{server.server_port}/")
    w.address.emit("activate")
    wait(lambda: view.get_title() == "Glacier Loopback")
    assert view.can_go_back()
    view.go_back()
    wait(lambda: view.get_title() == "Glacier Test")
    server.shutdown()
second = w.tab()
wait(lambda: second.get_title() == "Top Sites" and not second.is_loading())
assert w.tabs.get_n_pages() == 2
w.close_tab()
assert w.tabs.get_n_pages() == 1
w.destroy()
# Allow the web process to release its page before the temporary profile goes away.
del second, view, w
loop = GLib.MainLoop()
GLib.timeout_add(500, loop.quit)
loop.run()
print("WebKit file and loopback HTTP pages, history, sandbox, bookmarks and tabs passed")
