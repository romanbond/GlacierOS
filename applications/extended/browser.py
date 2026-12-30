"""A compact WebKitGTK browser with a separate search field and bookmark bar."""

import gi

gi.require_version("Gtk", "3.0")
gi.require_version("WebKit2", "4.1")
from gi.repository import Gtk, Gdk, GLib, WebKit2, Gio
import html
import json
import os
from pathlib import Path
import urllib.parse

ROOT = Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local/share")) / "glacier-suite"
ROOT.mkdir(mode=0o700, parents=True, exist_ok=True)
BOOKS = ROOT / "bookmarks.json"
CSS = b"""
#chrome {background-image:linear-gradient(#c9c9c9,#a7a7a7);border-bottom:1px solid #626262;padding:4px 7px;}
#chrome button {padding:1px 8px;min-height:21px;border-radius:4px;border:1px solid #777;
background-image:linear-gradient(#fafafa,#cacaca 50%,#bcbcbc 51%,#ededed);color:#181818}
#chrome entry {background:white;border:1px solid #888;min-height:22px;padding:0 6px;}
#query {border-radius:13px;}
#marks {background:#c7c7c7;padding:1px 8px;border-bottom:1px solid #8a8a8a;}
#marks button, tab button {border:none;background:none;box-shadow:none;padding:1px 7px;min-height:18px;font-size:12px;}
notebook header {background:#999;padding:0;}
notebook tab {background:#b4b4b4;border-right:1px solid #888;padding:1px 4px;min-height:22px;}
notebook tab:checked {background-image:linear-gradient(#eee,#d5d5d5);}
"""
HOME = """<!doctype html><meta charset="utf-8"><title>Top Sites</title>
<style>body{background:radial-gradient(ellipse at top,#4d5360,#171b23);color:white;
font:14px sans-serif;text-align:center;min-height:98vh;margin:0}h1{font-size:23px;padding-top:40px;margin:0 0 32px}
main{display:grid;grid-template-columns:repeat(3,1fr);gap:40px 25px;margin:auto;width:88%;max-width:960px}
a{color:white;text-decoration:none;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;padding-bottom:6px}
figure{margin:0 0 12px;height:125px;border-radius:7px;border:2px solid #bfc8d5;
box-shadow:0 5px 12px #101218,inset 0 1px 1px white;display:flex;align-items:center;justify-content:center;
font:bold 54px serif;background:linear-gradient(#fff6,#fff1 50%,#0001 51%,#fff2),var(--c)}
figure:hover{border-color:#87caff}small{display:block;margin-top:38px;color:#bbc5d2}</style>
<h1>Top Sites</h1><main>{cards}</main><small>Use the + button to add the current page to Bookmarks.</small>"""
SITES = [
    ("Debian", "https://www.debian.org/"),
    ("KDE", "https://kde.org/"),
    ("Wikipedia", "https://www.wikipedia.org/"),
    ("WebKit", "https://webkit.org/"),
    ("OpenStreetMap", "https://www.openstreetmap.org/"),
    ("Internet Archive", "https://archive.org/"),
]


def url_for(text):
    text = text.strip()
    if text.startswith(("https://", "http://", "file:///")):
        return text
    if text.startswith("/"):
        return Path(text).as_uri()
    if " " not in text and ("." in text or text.startswith("localhost")):
        return "https://" + text
    return "https://duckduckgo.com/?q=" + urllib.parse.quote_plus(text)


class Browser(Gtk.ApplicationWindow):
    def __init__(self, app):
        super().__init__(application=app, title="Browser")
        self.set_default_size(1000, 680)
        self.set_icon_name("glacier-browser")
        self.context = WebKit2.WebContext.get_default()
        self.context.set_sandbox_enabled(True)
        self.context.connect("download-started", self.download)
        self.context.get_cookie_manager().set_persistent_storage(
            str(ROOT / "cookies.sqlite"), WebKit2.CookiePersistentStorage.SQLITE
        )
        try:
            self.books = json.loads(BOOKS.read_text())
        except (OSError, ValueError):
            self.books = []
        self.downloads = set()
        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
        self.add(box)
        menus = Gtk.MenuBar()
        box.pack_start(menus, False, False, 0)
        for name, items in [
            (
                "File",
                [("New Tab", self.tab), ("Open File…", self.open_file), ("Close Tab", self.close_tab)],
            ),
            (
                "Edit",
                [
                    ("Cut", lambda: self.edit("Cut")),
                    ("Copy", lambda: self.edit("Copy")),
                    ("Paste", lambda: self.edit("Paste")),
                    ("Find…", self.find),
                ],
            ),
            (
                "View",
                [
                    ("Reload", self.refresh),
                    ("Zoom In", lambda: self.zoom(0.1)),
                    ("Zoom Out", lambda: self.zoom(-0.1)),
                    ("Actual Size", lambda: self.current().set_zoom_level(1)),
                ],
            ),
            (
                "History",
                [
                    ("Back", lambda: self.current().go_back()),
                    ("Forward", lambda: self.current().go_forward()),
                    ("Top Sites", lambda: self.navigate("")),
                ],
            ),
            ("Bookmarks", [("Add or Remove Bookmark", self.bookmark)]),
        ]:
            parent = Gtk.MenuItem(label=name)
            menus.append(parent)
            submenu = Gtk.Menu()
            parent.set_submenu(submenu)
            for label, fn in items:
                item = Gtk.MenuItem(label=label)
                item.connect("activate", lambda _, cb=fn: cb())
                submenu.append(item)
            if name == "Bookmarks":
                self.saved = submenu
        top = Gtk.Box(spacing=4, name="chrome")
        box.pack_start(top, False, False, 0)
        self.back = self.button(top, "◀", "Back", lambda: self.current().go_back())
        self.forward = self.button(top, "▶", "Forward", lambda: self.current().go_forward())
        self.reload = self.button(top, "↻", "Reload or stop", self.refresh)
        self.button(top, "+", "Bookmark this page", self.bookmark)
        self.address = Gtk.Entry(placeholder_text="Address")
        self.address.get_accessible().set_name("Address")
        self.address.connect("activate", lambda e: self.navigate(url_for(e.get_text())))
        top.pack_start(self.address, True, True, 3)
        query = Gtk.SearchEntry(name="query", placeholder_text="DuckDuckGo")
        query.get_accessible().set_name("Search with DuckDuckGo")
        query.connect(
            "activate",
            lambda e: self.navigate(
                "https://duckduckgo.com/?q=" + urllib.parse.quote_plus(e.get_text())
            ),
        )
        query.set_width_chars(18)
        top.pack_start(query, False, False, 0)
        self.button(top, "New Tab", "New Tab", lambda: self.tab())
        self.marks = Gtk.Box(name="marks")
        box.pack_start(self.marks, False, False, 0)
        self.rebuild()
        self.tabs = Gtk.Notebook(scrollable=True)
        self.tabs.connect("switch-page", lambda n, w, i: self.sync(w, True))
        box.pack_start(self.tabs, True, True, 0)
        self.status = Gtk.Label(xalign=0, margin_start=8)
        box.pack_start(self.status, False, False, 1)
        shortcuts = Gtk.AccelGroup()
        self.add_accel_group(shortcuts)
        for combo, fn in [
            ("<Control>t", self.tab),
            ("<Control>w", self.close_tab),
            ("<Control>l", self.focus_address),
            ("<Control>r", self.refresh),
            ("<Alt>Left", lambda: self.current().go_back()),
            ("<Alt>Right", lambda: self.current().go_forward()),
            ("<Control>d", self.bookmark),
            ("<Control>plus", lambda: self.zoom(0.1)),
            ("<Control>minus", lambda: self.zoom(-0.1)),
            ("<Control>f", self.find),
        ]:
            key, mods = Gtk.accelerator_parse(combo)
            shortcuts.connect(key, mods, Gtk.AccelFlags.VISIBLE, lambda *a, f=fn: (f(), True)[1])

    def open_file(self):
        dialog = Gtk.FileChooserDialog(
            title="Open File", transient_for=self, action=Gtk.FileChooserAction.OPEN
        )
        dialog.add_buttons("Cancel", Gtk.ResponseType.CANCEL, "Open", Gtk.ResponseType.OK)
        if dialog.run() == Gtk.ResponseType.OK:
            self.navigate(dialog.get_uri())
        dialog.destroy()

    def edit(self, command):
        focus = self.get_focus()
        if isinstance(focus, Gtk.Entry):
            focus.emit(command.lower() + "-clipboard")
        else:
            self.current().execute_editing_command(command)

    def find(self):
        dialog = Gtk.Dialog(title="Find on Page", transient_for=self, modal=True)
        dialog.add_button("Find", Gtk.ResponseType.OK)
        dialog.set_default_response(Gtk.ResponseType.OK)
        entry = Gtk.Entry(activates_default=True, margin=12)
        dialog.get_content_area().add(entry)
        dialog.show_all()
        controller = self.current().get_find_controller()
        controller.search_finish()
        if dialog.run() == Gtk.ResponseType.OK and entry.get_text():
            controller.search(
                entry.get_text(),
                WebKit2.FindOptions.CASE_INSENSITIVE | WebKit2.FindOptions.WRAP_AROUND,
                500,
            )
        dialog.destroy()

    def focus_address(self):
        self.address.grab_focus()
        self.address.select_region(0, -1)

    def zoom(self, delta):
        w = self.current()
        w.set_zoom_level(max(0.4, min(3, w.get_zoom_level() + delta)))

    def current(self):
        return self.tabs.get_nth_page(self.tabs.get_current_page())

    def button(self, box, label, tip, fn):
        b = Gtk.Button(label=label, tooltip_text=tip)
        b.get_accessible().set_name(tip if len(label) <= 1 else label)
        b.connect("clicked", lambda b: fn())
        box.pack_start(b, False, False, 0)
        return b

    def rebuild(self):
        for child in self.marks.get_children():
            self.marks.remove(child)
        self.button(self.marks, "▦  Top Sites", "Top Sites", lambda: self.navigate(""))
        for child in self.saved.get_children()[1:]:
            self.saved.remove(child)
        for name, url in self.books:
            item = Gtk.MenuItem(label=name[:65])
            item.connect("activate", lambda _, u=url: self.navigate(u))
            self.saved.append(item)
            item.show()
        for name, url in self.books[:5]:
            self.button(self.marks, name[:16], url, lambda u=url: self.navigate(u))
        self.marks.show_all()

    def bookmark(self):
        w = self.current()
        url = w.get_uri() or ""
        if not url.startswith(("http://", "https://", "file:///")) or url == "file:///":
            return
        remaining = [row for row in self.books if row[1] != url]
        if len(remaining) == len(self.books):
            remaining.insert(0, [w.get_title() or url, url])
        self.books = remaining
        tmp = BOOKS.with_suffix(".tmp")
        tmp.write_text(json.dumps(self.books))
        tmp.replace(BOOKS)
        self.rebuild()
        self.sync(w, True)

    def sync(self, w, force=False):
        if not force and w != self.current():
            return
        uri = w.get_uri() or ""
        if uri == "about:blank":
            uri = ""
        if force or not self.address.has_focus():
            self.address.set_text(uri)
        self.address.set_progress_fraction(w.get_estimated_load_progress() if w.is_loading() else 0)
        self.back.set_sensitive(w.can_go_back())
        self.forward.set_sensitive(w.can_go_forward())
        self.reload.set_label("×" if w.is_loading() else "↻")
        self.set_title((w.get_title() or uri or "Top Sites")[:110] + " — Browser")
        self.address.set_icon_from_icon_name(
            Gtk.EntryIconPosition.PRIMARY,
            "starred" if any(u == uri for n, u in self.books) else "text-html",
        )

    def navigate(self, url):
        w = self.current()
        if url:
            w.load_uri(url)
        else:
            colors = ["#a33158", "#176cb5", "#5c6674", "#3494ad", "#529145", "#ae7041"]
            cards = "".join(
                '<a href="{}"><figure style="--c:{}">{}</figure>{}</a>'.format(
                    html.escape(u), c, html.escape(n[:1]), html.escape(n)
                )
                for (n, u), c in zip(self.books + SITES, colors)
            )
            w.load_html(HOME.replace("{cards}", cards), None)
        w.grab_focus()
        self.sync(w, True)

    def tab(self, url="", related=None):
        w = (
            WebKit2.WebView.new_with_related_view(related)
            if related
            else WebKit2.WebView.new_with_context(self.context)
        )
        caption = Gtk.Box(spacing=5)
        title = Gtk.Label(label="New Tab", width_chars=19, ellipsize=3)
        caption.pack_start(title, True, True, 0)
        self.button(caption, "×", "Close Tab", lambda: self.close_tab(w))
        caption.show_all()
        w.show()
        index = self.tabs.append_page(w, caption)
        self.tabs.set_tab_reorderable(w, True)
        self.tabs.set_current_page(index)
        w.connect("notify::title", lambda view, p: title.set_text(view.get_title() or "New Tab"))
        for k in ["title", "is-loading", "estimated-load-progress", "uri"]:
            w.connect("notify::" + k, lambda view, p: self.sync(view))
        w.connect(
            "create", lambda view, action: self.tab(related=view) if action.is_user_gesture() else None
        )
        w.connect("close", lambda view: self.close_tab(view))
        w.connect("decide-policy", self.policy)
        if not related:
            self.navigate(url)
        return w

    def policy(self, view, decision, kind):
        if kind == WebKit2.PolicyDecisionType.RESPONSE and not decision.is_mime_type_supported():
            decision.download()
            return True
        return False

    def refresh(self):
        view = self.current()
        if view.is_loading():
            view.stop_loading()
        elif view.get_uri() == "about:blank":
            self.navigate("")
        else:
            view.reload()

    def close_tab(self, w=None):
        if self.tabs.get_n_pages() == 1:
            self.close()
        else:
            self.tabs.remove_page(self.tabs.page_num(w or self.current()))

    def download(self, context, item):
        def choose(download, name):
            d = Gtk.FileChooserDialog(
                title="Save Download", transient_for=self, action=Gtk.FileChooserAction.SAVE
            )
            d.add_buttons("Cancel", Gtk.ResponseType.CANCEL, "Save", Gtk.ResponseType.OK)
            d.set_do_overwrite_confirmation(True)
            d.set_current_folder(str(Path.home() / "Downloads"))
            d.set_current_name(Path(name).name)
            if d.run() == Gtk.ResponseType.OK:
                download.set_destination(d.get_uri())
                self.status.set_text("Downloading " + Path(d.get_filename()).name)
            else:
                download.cancel()
            d.destroy()
            return True

        self.downloads.add(item)
        item.connect("decide-destination", choose)
        item.connect("failed", lambda d, e: self.status.set_text(e.message))
        item.connect(
            "finished",
            lambda d: (
                self.downloads.discard(d),
                (
                    self.status.set_text("Download finished")
                    if d.get_destination() and d.get_estimated_progress() == 1
                    else None
                ),
            ),
        )


def run(args):
    GLib.set_prgname("org.glacier.browser")
    GLib.set_application_name("Browser")
    app = Gtk.Application(application_id="org.glacier.browser", flags=Gio.ApplicationFlags.NON_UNIQUE)

    def activate(app):
        css = Gtk.CssProvider()
        css.load_from_data(CSS)
        Gtk.StyleContext.add_provider_for_screen(
            Gdk.Screen.get_default(), css, Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION
        )
        w = Browser(app)
        w.tab(url_for(args[0]) if args else "")
        w.show_all()

    app.connect("activate", activate)
    return app.run([])
