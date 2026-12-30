"""A compact WebKitGTK browser with a separate search field and bookmark bar."""

import gi

gi.require_version("Gtk", "3.0")
gi.require_version("WebKit2", "4.1")
from gi.repository import Gtk, Gdk, GLib, WebKit2, Gio
import base64
import io
import topsites
from gi.repository import GdkPixbuf

try:
    import cairo

    gi.require_foreign("cairo")
except (ImportError, ValueError):
    cairo = None
import json
import os
from pathlib import Path
import urllib.parse

ROOT = Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local/share")) / "glacier-suite"
ROOT.mkdir(mode=0o700, parents=True, exist_ok=True)
BOOKS = ROOT / "bookmarks.json"
CSS = b"""
#chrome {background-image:linear-gradient(#bebebe,#a6a6a6);padding:3px 8px 4px;}
#chrome button {padding:0 6px;min-height:20px;min-width:14px;border-radius:4px;border:1px solid #666;
background-image:linear-gradient(#fafafa,#d4d4d4 47%,#c4c4c4 50%,#ebebeb);color:#222;box-shadow:0 1px #ddd;}
#chrome button:active {background-image:linear-gradient(#8b8b8b,#c3c3c3);box-shadow:inset 0 1px 3px #444;}
#chrome button:disabled {opacity:.58}
#chrome button#back {border-radius:4px 0 0 4px;border-right:0}
#chrome button#forward {border-radius:0 4px 4px 0}
#chrome entry {background:white;color:#111;border:1px solid #6c6c6c;min-height:20px;padding:0 5px;
font:13px sans-serif;box-shadow:inset 0 1px 2px #999,0 1px #d9d9d9;border-radius:4px;}
#chrome entry:focus {border-color:#397abc;box-shadow:0 0 3px 2px #7cbdfc,inset 0 1px 2px #bebebe}
#chrome entry#query {border-radius:13px;padding:0 9px;}
#chrome entry image {color:#545454;}
#marks {background-image:linear-gradient(#a6a6a6,#a2a2a2);padding:0 8px 2px;border-bottom:1px solid #595959;}
#marks button, notebook button {border:0;background:none;box-shadow:none;min-height:18px;min-width:15px;
border-radius:10px;padding:0 5px;color:#1c1c1c;font:bold 11px sans-serif;text-shadow:0 1px #d1d1d1;}
#marks button:hover, notebook button:hover {background:#686868;color:white;text-shadow:0 -1px #333}
notebook {border:0;padding:0}
notebook header {background:linear-gradient(#858585,#a1a1a1);padding:0;margin:0;border-bottom:1px solid #494949;}
notebook header tabs {padding:0;margin:0}
notebook tab {background:linear-gradient(#8b8b8b,#b8b8b8);border:0;border-right:1px solid #696969;
box-shadow:none;padding:1px 4px;min-height:21px;min-width:50px;margin:0;color:#222;font:12px sans-serif;}
notebook tab:checked {background:linear-gradient(#aaa,#dedede);box-shadow:inset 1px 0 #cdcdcd;}
notebook tab label {color:#111;text-shadow:0 1px #dedede;}
notebook button {padding:0 2px;}
#status {background-image:linear-gradient(#ccc,#a8a8a8);padding:1px 9px;font:11px sans-serif;color:#222;border-top:1px solid #646464;}
"""

GLYPHS = {
    "Back": '<path d="M3 8 12 2v12Z"/>',
    "Forward": '<path d="M13 8 4 2v12Z"/>',
    "Bookmark this page": '<path d="M7 1h2v6h6v2H9v6H7V9H1V7h6Z"/>',
    "Top Sites": "".join(
        f'<rect x="{1+x*5}" y="{1+y*5}" width="4" height="4" rx=".6"/>'
        for x in range(3)
        for y in range(3)
    ),
    "Show All Bookmarks": '<path fill-rule="evenodd" d="M0 2q4-1 8 1 4-2 8-1v12q-4-1-8 1-4-2-8-1Zm1.5 1.5v9q3-.5 5.7.8v-9q-2.5-1.5-5.7-.8zm13 0v9q-3-.5-5.7.8v-9q2.5-1.5 5.7-.8z"/>',
}


def glyph(name):
    data = (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" fill="#333">{GLYPHS[name]}</svg>'
    )
    loader = GdkPixbuf.PixbufLoader.new_with_type("svg")
    loader.write(data.encode())
    loader.close()
    return Gtk.Image.new_from_pixbuf(loader.get_pixbuf())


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
        self.set_default_size(1090, 718)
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
        self.history = []
        self.snapshots = {}
        self.generation = 0
        self.always_tabs = False
        self.menus = Gtk.MenuBar()
        box.pack_start(self.menus, False, False, 0)
        self.commands = {}
        for name, items in [
            (
                "File",
                [
                    ("NewTab", "New Tab", self.tab),
                    ("OpenFile", "Open File…", self.open_file),
                    ("CloseTab", "Close Tab", self.close_tab),
                ],
            ),
            (
                "Edit",
                [
                    ("Cut", "Cut", lambda: self.edit("Cut")),
                    ("Copy", "Copy", lambda: self.edit("Copy")),
                    ("Paste", "Paste", lambda: self.edit("Paste")),
                    ("Find", "Find…", self.find),
                ],
            ),
            (
                "View",
                [
                    ("Reload", "Reload", self.refresh),
                    ("ZoomIn", "Zoom In", lambda: self.zoom(0.1)),
                    ("ZoomOut", "Zoom Out", lambda: self.zoom(-0.1)),
                    ("ActualSize", "Actual Size", lambda: self.current().set_zoom_level(1)),
                    ("ToggleTabs", "Toggle Tab Bar", self.toggle_tabs),
                ],
            ),
            (
                "History",
                [
                    ("Back", "Back", lambda: self.current().go_back()),
                    ("Forward", "Forward", lambda: self.current().go_forward()),
                    ("TopSites", "Show Top Sites", lambda: self.navigate("")),
                    ("History", "Show All History", lambda: self.library(False)),
                    ("ClearHistory", "Clear History…", self.clear_history),
                ],
            ),
            (
                "Bookmarks",
                [
                    ("Bookmarks", "Show All Bookmarks", lambda: self.library(True)),
                    ("Bookmark", "Add or Remove Bookmark", self.bookmark),
                ],
            ),
            (
                "Window",
                [
                    ("Minimize", "Minimize", self.iconify),
                    (
                        "Zoom",
                        "Zoom",
                        lambda: self.unmaximize() if self.is_maximized() else self.maximize(),
                    ),
                    ("Next", "Next Tab", lambda: self.cycle(1)),
                    ("Previous", "Previous Tab", lambda: self.cycle(-1)),
                ],
            ),
            ("Help", [("Help", "Browser Help", self.help_dialog)]),
        ]:
            parent = Gtk.MenuItem(label=name)
            self.menus.append(parent)
            submenu = Gtk.Menu()
            parent.set_submenu(submenu)
            for code, label, fn in items:
                item = Gtk.MenuItem(label=label)
                item.connect("activate", lambda _, cb=fn: cb())
                submenu.append(item)
                self.commands[code] = fn
            if name == "Bookmarks":
                self.saved = submenu
        top = Gtk.Box(spacing=8, name="chrome")
        box.pack_start(top, False, False, 0)
        nav = Gtk.Box()
        top.pack_start(nav, False, False, 0)
        self.back = self.button(nav, "", "Back", lambda: self.current().go_back())
        self.back.set_name("back")
        self.forward = self.button(nav, "", "Forward", lambda: self.current().go_forward())
        self.forward.set_name("forward")
        self.button(top, "", "Bookmark this page", self.bookmark)
        self.address = Gtk.Entry(placeholder_text="Go to this address")
        self.address.get_accessible().set_name("Address")
        self.address.connect("activate", lambda e: self.navigate(url_for(e.get_text())))
        self.address.set_icon_tooltip_text(Gtk.EntryIconPosition.SECONDARY, "Reload or stop")
        self.address.connect(
            "icon-release",
            lambda e, pos, ev: (
                self.refresh() if pos == Gtk.EntryIconPosition.SECONDARY else self.bookmark()
            ),
        )
        top.pack_start(self.address, True, True, 0)
        self.query = Gtk.SearchEntry(name="query", placeholder_text="DuckDuckGo")
        self.query.get_accessible().set_name("Search with DuckDuckGo")
        self.query.connect(
            "activate",
            lambda e: self.navigate("https://duckduckgo.com/?q=" + urllib.parse.quote_plus(e.get_text())),
        )
        self.query.set_width_chars(20)
        top.pack_start(self.query, False, False, 0)
        self.marks = Gtk.Box(name="marks")
        box.pack_start(self.marks, False, False, 0)
        self.rebuild()
        self.tabs = Gtk.Notebook(scrollable=True, show_border=False, show_tabs=False)
        self.tabs.connect("switch-page", lambda n, w, i: self.sync(w, True))
        new = Gtk.Button(label="+", tooltip_text="New Tab")
        new.get_accessible().set_name("New Tab")
        new.connect("clicked", lambda _: self.tab())
        self.tabs.set_action_widget(new, Gtk.PackType.END)
        new.show()
        box.pack_start(self.tabs, True, True, 0)
        self.status = Gtk.Label(name="status", xalign=0, ellipsize=3)
        self.status.set_no_show_all(True)
        self.status.connect("notify::label", lambda s, p: s.set_visible(bool(s.get_text())))
        box.pack_start(self.status, False, False, 0)
        self.export_menu(app)
        shortcuts = Gtk.AccelGroup()
        self.add_accel_group(shortcuts)
        for combo, fn in [
            ("<Control>t", self.tab),
            ("<Control>o", self.open_file),
            ("<Control>k", lambda: (self.query.grab_focus(), self.query.select_region(0, -1))),
            ("<Control>0", self.commands["ActualSize"]),
            ("<Control>m", self.iconify),
            ("<Control>h", self.commands["History"]),
            ("<Control>Tab", self.commands["Next"]),
            ("<Control><Shift>ISO_Left_Tab", self.commands["Previous"]),
            ("F10", lambda: self.menus.set_visible(not self.menus.get_visible())),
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

    def export_menu(self, app):
        # The active Plasma task selects a process-specific service. Never accept a URL or script here.
        bus = app.get_dbus_connection()
        if not bus:
            return

        def integrated():
            self.menus.set_no_show_all(True)
            self.menus.hide()

        self.commands["Integrated"] = integrated
        methods = "".join(f'<method name="{name}"/>' for name in self.commands)
        spec = Gio.DBusNodeInfo.new_for_xml(
            '<node><interface name="org.glacier.Browser">' + methods + "</interface></node>"
        )

        def invoke(connection, sender, path, interface, method, parameters, invocation):
            invocation.return_value(None)
            GLib.idle_add(lambda: (self.commands[method](), False)[1])

        token = bus.register_object("/Menu", spec.interfaces[0], invoke, None, None)
        owner = Gio.bus_own_name_on_connection(
            bus, f"org.glacier.Browser.p{os.getpid()}", Gio.BusNameOwnerFlags.NONE, None, None
        )
        self.connect("destroy", lambda w: (bus.unregister_object(token), Gio.bus_unown_name(owner)))

    def cycle(self, direction):
        self.tabs.set_current_page((self.tabs.get_current_page() + direction) % self.tabs.get_n_pages())

    def toggle_tabs(self):
        self.always_tabs = not self.always_tabs
        self.tabs.set_show_tabs(self.always_tabs or self.tabs.get_n_pages() > 1)

    def help_dialog(self):
        d = Gtk.MessageDialog(
            transient_for=self, modal=True, buttons=Gtk.ButtonsType.CLOSE, text="Browser"
        )
        d.format_secondary_text(
            "Ctrl+L   Address\nCtrl+K   Search\nCtrl+T   New tab\nCtrl+W   Close tab\nCtrl+D   Add or remove bookmark\nCtrl+H   History\nF10   Toggle local menus\n\nTop Sites uses local illustrations and session previews. Edit changes the grid size for this page."
        )
        d.run()
        d.destroy()

    def clear_history(self):
        d = Gtk.MessageDialog(
            transient_for=self,
            modal=True,
            buttons=Gtk.ButtonsType.CANCEL,
            text="Clear this window’s history and previews?",
        )
        d.format_secondary_text("This keeps bookmarks, cookies and each tab’s Back and Forward list.")
        d.add_button("Clear", Gtk.ResponseType.OK)
        if d.run() == Gtk.ResponseType.OK:
            self.generation += 1
            self.history.clear()
            self.snapshots.clear()
            for i in range(self.tabs.get_n_pages()):
                w = self.tabs.get_nth_page(i)
                if w.get_uri() == "about:blank":
                    w.load_html(topsites.page(self.books, [], {}), None)
        d.destroy()

    def library(self, bookmarks):
        d = Gtk.Dialog(title="Bookmarks" if bookmarks else "History", transient_for=self, modal=True)
        d.set_default_size(620, 400)
        d.add_buttons("Cancel", Gtk.ResponseType.CANCEL, "Open", Gtk.ResponseType.OK)
        field = Gtk.SearchEntry(
            placeholder_text="Search Bookmarks" if bookmarks else "Search History", margin=8
        )
        box = d.get_content_area()
        box.pack_start(field, False, False, 0)
        scroll = Gtk.ScrolledWindow()
        box.pack_start(scroll, True, True, 0)
        data = Gtk.ListStore(str, str)
        view = Gtk.TreeView(model=data)
        for i, title in enumerate(["Title", "Address"]):
            col = Gtk.TreeViewColumn(title, Gtk.CellRendererText(ellipsize=3), text=i)
            col.set_expand(True)
            col.set_min_width(180)
            view.append_column(col)
        scroll.add(view)

        def search(*_):
            data.clear()
            for title, url in self.books if bookmarks else self.history:
                if field.get_text().casefold() in (title + " " + url).casefold():
                    data.append([title, url])
            view.get_selection().select_path(0)

        field.connect("changed", search)
        field.connect("activate", lambda _: d.response(Gtk.ResponseType.OK))
        view.connect("row-activated", lambda *_: d.response(Gtk.ResponseType.OK))
        search()
        d.show_all()
        if d.run() == Gtk.ResponseType.OK:
            model, row = view.get_selection().get_selected()
            if row is not None:
                self.navigate(model[row][1])
        d.destroy()

    def remember(self, view, event):
        if event != WebKit2.LoadEvent.FINISHED:
            return
        uri = view.get_uri() or ""
        if not uri.startswith(("http://", "https://", "file:///")) or (
            uri.startswith("https://") and view.get_tls_info()[2]
        ):
            return
        self.history = [(view.get_title() or uri, uri)] + [row for row in self.history if row[1] != uri][
            :99
        ]
        if not cairo or self.current() != view or not view.get_mapped():
            return
        generation = self.generation

        def received(w, result):
            try:
                surface = w.get_snapshot_finish(result)
                if (
                    generation != self.generation
                    or w.get_uri() != uri
                    or not surface
                    or not surface.get_width()
                ):
                    return
                thumb = cairo.ImageSurface(cairo.FORMAT_RGB24, 400, 260)
                ctx = cairo.Context(thumb)
                scale = max(400 / surface.get_width(), 260 / surface.get_height())
                ctx.scale(scale, scale)
                ctx.set_source_surface(surface, 0, 0)
                ctx.paint()
                stream = io.BytesIO()
                thumb.write_to_png(stream)
                self.snapshots.pop(uri, None)
                self.snapshots[uri] = base64.b64encode(stream.getvalue()).decode("ascii")
                if len(self.snapshots) > 20:
                    del self.snapshots[next(iter(self.snapshots))]
            except GLib.Error:
                pass

        view.get_snapshot(WebKit2.SnapshotRegion.VISIBLE, WebKit2.SnapshotOptions.NONE, None, received)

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
        if tip in GLYPHS:
            b.set_image(glyph(tip))
            b.set_always_show_image(True)
        b.get_accessible().set_name(tip if len(label) <= 1 else label)
        b.connect("clicked", lambda b: fn())
        box.pack_start(b, False, False, 0)
        return b

    def rebuild(self):
        for child in self.marks.get_children():
            self.marks.remove(child)
        self.button(self.marks, "", "Show All Bookmarks", lambda: self.library(True))
        self.button(self.marks, "", "Top Sites", lambda: self.navigate(""))
        for i in (0, 1, 3, 5):
            name, url = topsites.SITES[i]
            self.button(self.marks, name, url, lambda u=url: self.navigate(u))
        self.button(self.marks, "History ▾", "Show All History", lambda: self.library(False))
        for child in self.saved.get_children()[2:]:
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
        self.address.set_icon_from_icon_name(
            Gtk.EntryIconPosition.SECONDARY,
            "process-stop-symbolic" if w.is_loading() else "view-refresh-symbolic",
        )
        self.back.set_sensitive(w.can_go_back())
        self.forward.set_sensitive(w.can_go_forward())

        self.set_title((w.get_title() or uri or "Top Sites")[:110])
        self.address.set_icon_from_icon_name(
            Gtk.EntryIconPosition.PRIMARY,
            "starred" if any(u == uri for n, u in self.books) else "internet-web-browser",
        )

    def navigate(self, url):
        w = self.current()
        if url:
            w.load_uri(url)
        else:
            w.load_html(topsites.page(self.books, self.history, self.snapshots), None)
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
        self.button(caption, "×", "Close Tab", lambda: self.close_tab(w))
        caption.pack_start(title, True, True, 0)
        caption.show_all()
        w.show()
        index = self.tabs.append_page(w, caption)
        self.tabs.set_tab_reorderable(w, True)
        self.tabs.child_set_property(w, "tab-expand", True)
        self.tabs.set_show_tabs(self.always_tabs or self.tabs.get_n_pages() > 1)
        w.connect("load-changed", self.remember)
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
            self.tabs.set_show_tabs(self.always_tabs or self.tabs.get_n_pages() > 1)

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
