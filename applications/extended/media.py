"""Local media libraries index paths. Originals stay in their existing folders."""

from common import *
from PyQt6.QtMultimedia import QAudioOutput, QMediaPlayer
from PyQt6.QtGui import QImageReader, QShortcut
import mutagen

AUDIO = {".mp3", ".m4a", ".ogg", ".opus", ".flac", ".wav", ".aac"}
PICTURES = {".png", ".jpeg", ".jpg", ".bmp", ".webp", ".gif", ".tif", ".tiff"}


def track(path):
    data = {
        "title": path.stem,
        "artist": "Unknown Artist",
        "album": "Unknown Album",
        "seconds": 0,
        "lists": [],
    }
    try:
        meta = mutagen.File(path, easy=True)
        if meta:
            for key in ("title", "artist", "album"):
                value = meta.get(key)
                if value:
                    data[key] = str(value[0])
        if meta is not None:
            data["seconds"] = int(meta.info.length)
    except (OSError, mutagen.MutagenError, ValueError, TypeError):
        pass
    return data


def scan(paths, music):
    result = {}
    for path in paths:
        root = Path(path)
        for f in root.rglob("*") if root.is_dir() else [root]:
            if (
                f.suffix.lower() not in (AUDIO if music else PICTURES)
                or not f.is_file()
                or f.is_symlink()
            ):
                continue
            if music:
                data = track(f)
            else:
                from datetime import datetime

                data = {
                    "title": f.name,
                    "date": datetime.fromtimestamp(f.stat().st_mtime).strftime("%Y-%m-%d"),
                    "lists": [],
                }
            result[str(f.absolute())] = data
    return result


def duration(seconds):
    return f"{seconds//60}:{seconds%60:02d}" if seconds else "—"


class Library(Window):
    def __init__(self, music):
        super().__init__("Music" if music else "Photos", 958, 580)
        self.music = music
        self.store = Store("tracks" if music else "photos")
        self.collections = Store("playlists" if music else "albums")
        self.kind = "Playlist" if music else "Album"
        self.groups = sidebar(
            [
                (
                    "Library",
                    [
                        (
                            "Music" if music else "Photos",
                            "audio-x-generic" if music else "image-x-generic",
                        ),
                        ("Favorites", "emblem-favorite"),
                    ],
                ),
                (self.kind + "s", [(v, "folder") for k, v in self.collections.all()]),
            ]
        )
        self.groups.currentRowChanged.connect(self.refresh)
        self.button("Import…", self.add_files, "Ctrl+O")
        self.menu.addAction("Import Folder…", self.add_folder)
        self.menu.addAction("New " + self.kind + "…", self.create)
        self.menu.addAction("Remove from Library…", self.remove)
        self.menu.addAction("Add to or Remove from Favorites", lambda: self.tag("Favorites"))
        self.button("Add to…", self.add_to)
        self.setAcceptDrops(True)

    def empty_library(self):
        page = QWidget()
        v = QVBoxLayout(page)
        v.addStretch()
        icon = QLabel()
        name = "music" if self.music else "photos"
        icon.setPixmap(QIcon.fromTheme("glacier-" + name).pixmap(94, 94))
        v.addWidget(icon, 0, CENTER)
        title = QLabel("Music Library" if self.music else "Photo Library")
        title.setStyleSheet("font-size:18px;font-weight:bold;")
        v.addWidget(title, 0, CENTER)
        v.addWidget(QLabel("Add files without moving the originals."), 0, CENTER)
        buttons = QHBoxLayout()
        buttons.addStretch()
        for label, fn in [("Import Files…", self.add_files), ("Import Folder…", self.add_folder)]:
            b = QPushButton(label)
            b.clicked.connect(fn)
            buttons.addWidget(b)
        buttons.addStretch()
        v.addLayout(buttons)
        v.addStretch()
        if not self.music:
            page.setStyleSheet("QWidget{background:#35373b;}QLabel{color:white;}")
        return page

    def dragEnterEvent(self, e):
        if e.mimeData().hasUrls() and all(u.isLocalFile() for u in e.mimeData().urls()):
            e.acceptProposedAction()

    def dropEvent(self, e):
        self.add([u.toLocalFile() for u in e.mimeData().urls() if u.isLocalFile()])

    def add_files(self):
        paths, _ = QFileDialog.getOpenFileNames(
            self, "Import", str(Path.home() / ("Music" if self.music else "Pictures"))
        )
        if paths:
            self.add(paths)

    def add_folder(self):
        path = QFileDialog.getExistingDirectory(self, "Import Folder")
        if path:
            self.add([path])

    def add(self, paths):
        music = self.music

        def done(rows):
            for path, info in rows.items():
                info["lists"] = self.store.get(path, {}).get("lists", [])
                self.store.put(info, path)
            self.groups.setCurrentRow(1)
            self.refresh()
            self.statusBar().showMessage("Indexed " + quantity(len(rows), "file"), 3000)

        self.work(lambda: scan(paths, music), done, "Reading local files…")

    def create(self):
        name, ok = QInputDialog.getText(self, "New " + self.kind, "Name")
        name = name.strip()
        if not ok or not name or name in ("Favorites", "Photos", "Music"):
            return
        if self.collections.get(name):
            return
        self.collections.put(name, name)
        QListWidgetItem(QIcon.fromTheme("folder"), name, self.groups)
        return name

    def add_to(self):
        if not self.items.selectedItems():
            return
        m = QMenu(self)
        for name in ["Favorites"] + [v for k, v in self.collections.all()]:
            selected = all(
                name
                in self.store.get(i.data(0, USER) if self.music else i.data(USER), {}).get("lists", [])
                for i in self.items.selectedItems()
            )
            a = m.addAction(("Remove from " if selected else "Add to ") + name)
            a.triggered.connect(lambda _, n=name: self.tag(n))
        a = m.addAction("New " + self.kind + "…")
        a.triggered.connect(lambda: self.tag(self.create()))
        m.exec(self.mapToGlobal(self.bar.geometry().bottomLeft()))

    def keys(self):
        return [i.data(0, USER) if self.music else i.data(USER) for i in self.items.selectedItems()]

    def tag(self, name):
        if not name:
            return
        rows = [(k, self.store.get(k)) for k in self.keys()]
        remove = all(name in d["lists"] for k, d in rows)
        for k, d in rows:
            if remove:
                d["lists"].remove(name)
            elif name not in d["lists"]:
                d["lists"].append(name)
            self.store.put(d, k)
        self.refresh()

    def remove(self):
        if self.keys() and self.confirm(
            "Remove the selected entries from the library? The files will stay on disk."
        ):
            for key in self.keys():
                self.store.remove(key)
            self.refresh()

    def rows(self):
        group = self.groups.currentItem().text()
        for path, data in self.store.all():
            if self.groups.currentRow() != 1 and group not in data["lists"]:
                continue
            if self.filter.text().casefold() in str(data).casefold():
                yield path, data


class Music(Library):
    def __init__(self):
        super().__init__(True)
        self.bar.addSeparator()
        self.button("Previous", lambda: self.advance(-1), "", "media-skip-backward")
        self.play = self.button("▶", self.toggle, "", "media-playback-start")
        self.button("Next", lambda: self.advance(1), "", "media-skip-forward")
        self.lcd = QLabel("Music")
        self.lcd.setTextFormat(Qt.TextFormat.PlainText)
        self.lcd.setAlignment(CENTER)
        self.lcd.setFixedHeight(44)
        self.lcd.setMinimumWidth(200)
        self.lcd.setStyleSheet(
            "border:1px solid #797d70;border-radius:6px;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #eceedd,stop:1 #c6ceba);color:#252d22;"
        )
        self.bar.addWidget(self.lcd)
        self.volume = QSlider(HORIZONTAL)
        self.volume.setFixedWidth(92)
        self.volume.setRange(0, 100)
        self.volume.setValue(65)
        self.bar.addWidget(self.volume)
        self.filter = self.search(self.refresh)
        self.items = table(["Name", "Time", "Artist", "Album"])
        self.items.setSelectionMode(QAbstractItemView.SelectionMode.ExtendedSelection)
        for i, width in enumerate([278, 70, 185]):
            self.items.setColumnWidth(i, width)
        self.items.itemDoubleClicked.connect(lambda i, _: self.start(i.data(0, USER)))
        self.pages = QStackedWidget()
        self.pages.addWidget(self.items)
        self.pages.addWidget(self.empty_library())
        self.split(self.groups, self.pages, sizes=[178, 780])
        self.output = QAudioOutput(self)
        self.output.setVolume(0.65)
        self.volume.valueChanged.connect(lambda n: self.output.setVolume(n / 100))
        self.player = QMediaPlayer(self)
        self.player.setAudioOutput(self.output)
        self.seek = QSlider(HORIZONTAL)
        self.seek.setFixedWidth(195)
        self.statusBar().addPermanentWidget(self.seek)
        self.player.durationChanged.connect(lambda n: self.seek.setRange(0, int(n)))
        self.player.positionChanged.connect(self.progress)
        self.player.playingChanged.connect(
            lambda on: self.play.defaultAction().setIcon(
                QIcon.fromTheme("media-playback-pause" if on else "media-playback-start")
            )
        )
        self.player.errorOccurred.connect(lambda e, s: self.status.setText(s))
        self.player.mediaStatusChanged.connect(self.ended)
        self.seek.sliderMoved.connect(self.player.setPosition)
        QShortcut(
            QKeySequence("Space"),
            self.items,
            activated=self.toggle,
            context=Qt.ShortcutContext.WidgetShortcut,
        )
        self.refresh()

    def refresh(self, *_):
        self.items.clear()
        self.order = []
        seconds = 0
        for path, d in sorted(
            self.rows(), key=lambda x: (x[1]["artist"], x[1]["album"], x[1]["title"])
        ):
            row = QTreeWidgetItem(
                self.items, [d["title"], duration(d["seconds"]), d["artist"], d["album"]]
            )
            row.setData(0, USER, path)
            self.order.append(path)
            seconds += d["seconds"]
        self.pages.setCurrentIndex(1 if not self.store.populated() else 0)
        self.status.setText(
            quantity(len(self.order), "track") + f"    •    {duration(seconds)}"
            if self.order
            else "Import local audio files or drag them here."
        )

    def open_path(self, path):
        p = Path(path)
        if p.is_file() and p.suffix.lower() in AUDIO:
            path = str(p.absolute())
            if not self.store.get(path):
                self.store.put(track(p), path)
            self.refresh()
            self.start(path)

    def progress(self, n):
        if not self.seek.isSliderDown():
            self.seek.setValue(int(n))
        self.seek.setToolTip(duration(int(n / 1000)))

    def start(self, path):
        if not Path(path).is_file():
            return self.warn("This file is unavailable.")
        data = self.store.get(path)
        if not data:
            return
        self.lcd.setText(data["title"][:36] + "\n" + data["artist"][:36])
        self.player.setSource(QUrl.fromLocalFile(path))
        self.player.play()
        if path in self.order:
            self.items.setCurrentItem(self.items.topLevelItem(self.order.index(path)))

    def toggle(self):
        path = self.player.source().toLocalFile()
        if self.keys() and self.keys()[0] != path:
            self.start(self.keys()[0])
        elif self.player.isPlaying():
            self.player.pause()
        elif path:
            self.player.play()
        elif self.order:
            self.start(self.order[0])

    def advance(self, n):
        path = self.player.source().toLocalFile()
        i = self.order.index(path) + n if path in self.order else 0
        if 0 <= i < len(self.order):
            self.start(self.order[i])

    def ended(self, status):
        if status == QMediaPlayer.MediaStatus.EndOfMedia:
            QTimer.singleShot(0, lambda: self.advance(1))


class Photos(Library):
    def __init__(self):
        super().__init__(False)
        self.button("Library", self.library)
        self.button("Slideshow", self.slideshow)
        self.button("Preview", self.preview)
        self.filter = self.search(self.refresh)
        self.items = QListWidget()
        self.items.setViewMode(QListView.ViewMode.IconMode)
        self.items.setMovement(QListView.Movement.Static)
        self.items.setResizeMode(QListView.ResizeMode.Adjust)
        self.items.setSelectionMode(QAbstractItemView.SelectionMode.ExtendedSelection)
        self.items.setStyleSheet(
            "QListWidget{background:#303235;color:white;border:none;} QListWidget::item:selected{background:#3067b2;}"
        )
        self.items.itemDoubleClicked.connect(lambda row: self.show_photo(self.items.row(row)))
        self.pages = QStackedWidget()
        self.pages.addWidget(self.items)
        self.canvas = QLabel()
        self.canvas.setAlignment(CENTER)
        self.canvas.setSizePolicy(QSizePolicy.Policy.Ignored, QSizePolicy.Policy.Ignored)
        self.canvas.setStyleSheet("background:#151619;color:white;")
        self.pages.addWidget(self.canvas)
        self.pages.addWidget(self.empty_library())
        self.split(self.groups, self.pages, sizes=[178, 780])
        self.zoom = QSlider(HORIZONTAL)
        self.zoom.setRange(76, 264)
        self.zoom.setValue(162)
        self.zoom.setFixedWidth(126)
        self.zoom.valueChanged.connect(self.resize_icons)
        self.statusBar().addPermanentWidget(self.zoom)
        self.resize_icons(162)
        self.current = 0
        self.slide = QTimer(self)
        self.slide.setInterval(3500)
        self.slide.timeout.connect(lambda: self.show_photo(self.current + 1))
        self.loader = QTimer(self)
        self.loader.timeout.connect(self.thumbnail)
        for key, fn in [
            ("Escape", self.library),
            ("Left", lambda: self.show_photo(self.current - 1)),
            ("Right", lambda: self.show_photo(self.current + 1)),
        ]:
            QShortcut(
                QKeySequence(key), self.canvas, activated=fn, context=Qt.ShortcutContext.WidgetShortcut
            )
        self.canvas.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.refresh()

    def resize_icons(self, n):
        self.items.setIconSize(QSize(n, n))
        self.items.setGridSize(QSize(n + 26, n + 32))

    def refresh(self, *_):
        self.loader.stop()
        self.library()
        self.items.clear()
        for path, d in sorted(self.rows(), key=lambda x: x[1]["date"], reverse=True):
            item = QListWidgetItem(QIcon.fromTheme("image-x-generic"), d["title"], self.items)
            item.setData(USER, path)
        if not self.store.populated():
            self.pages.setCurrentIndex(2)
        self.cursor_index = 0
        self.loader.start(10)
        self.status.setText(
            quantity(self.items.count(), "photo")
            if self.items.count()
            else "Import images or drag a folder here."
        )

    def read(self, path, bounds):
        r = QImageReader(path)
        r.setAutoTransform(True)
        s = r.size()
        if not s.isValid() or s.width() * s.height() > 60000000:
            return QPixmap()
        r.setScaledSize(s.scaled(bounds, Qt.AspectRatioMode.KeepAspectRatio).boundedTo(s))
        return QPixmap.fromImage(r.read())

    def thumbnail(self):
        item = self.items.item(self.cursor_index)
        if not item:
            self.loader.stop()
            self.items.doItemsLayout()
            return
        pix = self.read(item.data(USER), QSize(256, 256))
        if not pix.isNull():
            item.setIcon(QIcon(pix))
        self.cursor_index += 1

    def library(self):
        self.slide.stop()
        self.pages.setCurrentIndex(0 if self.store.populated() else 2)
        self.status.setText(quantity(self.items.count(), "photo"))

    def show_photo(self, n):
        if not self.items.count():
            return
        self.current = n % self.items.count()
        self.items.setCurrentRow(self.current)
        path = self.items.currentItem().data(USER)
        self.pages.setCurrentIndex(1)
        self.canvas.setFocus()
        pix = self.read(path, self.pages.size())
        if pix.isNull():
            self.canvas.setText("Image unavailable")
        else:
            self.canvas.setPixmap(pix)
        self.status.setText(f"{Path(path).name}   •   {self.current+1} of {self.items.count()}")

    def slideshow(self):
        if self.slide.isActive():
            return self.library()
        if self.items.count():
            self.show_photo(max(0, self.items.currentRow()))
            self.slide.start()

    def preview(self):
        if self.keys():
            launch("viewer", self.keys()[0])

    def open_path(self, path):
        self.add([path])
