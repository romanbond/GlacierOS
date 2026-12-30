"""Shared Qt controls, private user data and background operations."""

import json
import os
import sqlite3
import uuid
from pathlib import Path
from PyQt6.QtCore import Qt, QThread, pyqtSignal, QTimer, QUrl, QProcess, QSize
from PyQt6.QtGui import QIcon, QKeySequence, QAction, QColor, QPainter, QPen, QPixmap
from PyQt6.QtWidgets import *

DATA = Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local/share")) / "glacier-suite"
DATA.mkdir(mode=0o700, parents=True, exist_ok=True)
USER = Qt.ItemDataRole.UserRole
CENTER = Qt.AlignmentFlag.AlignCenter
HORIZONTAL = Qt.Orientation.Horizontal
VERTICAL = Qt.Orientation.Vertical
SIDEBAR = """
QListWidget {background:#dbe4ed; border:0; border-right:1px solid #a2acb7; outline:none}
QListWidget::item {padding:4px 8px;}
QListWidget::item:selected {background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #82a4cf,stop:1 #41699f);color:white;}
"""


def quantity(n, noun):
    return f"{n} {noun}" + ("" if n == 1 else "s")


class Store:
    """Keep independent records so concurrent windows do not replace whole collections."""

    def __init__(self, group):
        self.group = group
        path = DATA / "library.sqlite"
        if not path.exists():
            path.touch(mode=0o600, exist_ok=True)
        self.db = sqlite3.connect(path)
        self.db.execute(
            "CREATE TABLE IF NOT EXISTS records (category TEXT, id TEXT, value TEXT, PRIMARY KEY(category,id))"
        )

    def all(self):
        return [
            (key, json.loads(value))
            for key, value in self.db.execute(
                "SELECT id,value FROM records WHERE category=? ORDER BY rowid DESC", (self.group,)
            )
        ]

    def populated(self):
        return self.db.execute("SELECT 1 FROM records WHERE category=? LIMIT 1", (self.group,)).fetchone() is not None

    def get(self, key, default=None):
        row = self.db.execute(
            "SELECT value FROM records WHERE category=? AND id=?", (self.group, key)
        ).fetchone()
        return json.loads(row[0]) if row else default

    def put(self, value, key=None):
        key = key or uuid.uuid4().hex
        with self.db:
            self.db.execute(
                "INSERT OR REPLACE INTO records VALUES (?,?,?)", (self.group, key, json.dumps(value))
            )
        return key

    def remove(self, key):
        with self.db:
            self.db.execute("DELETE FROM records WHERE category=? AND id=?", (self.group, key))


class Task(QThread):
    success = pyqtSignal(object)
    failure = pyqtSignal(str)

    def run(self):
        try:
            self.success.emit(self.fn())
        except Exception as exc:
            self.failure.emit(str(exc) or type(exc).__name__)


def table(headers):
    t = QTreeWidget()
    t.setHeaderLabels(headers)
    t.setAccessibleName(", ".join(headers))
    t.setAlternatingRowColors(True)
    t.setRootIsDecorated(False)
    t.setUniformRowHeights(True)
    t.setFrameShape(QFrame.Shape.NoFrame)
    t.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
    t.setStyleSheet("QTreeView::item{height:23px} QTreeView{alternate-background-color:#edf3fb}")
    return t


def sidebar(groups):
    s = QListWidget()
    s.setStyleSheet(SIDEBAR)
    s.setAccessibleName(", ".join(title for title, _ in groups))
    s.setMaximumWidth(205)
    s.setMinimumWidth(135)
    for title, rows in groups:
        h = QListWidgetItem(title.upper(), s)
        h.setFlags(Qt.ItemFlag.NoItemFlags)
        h.setForeground(QColor("#53677b"))
        font = h.font()
        font.setBold(True)
        font.setPixelSize(11)
        h.setFont(font)
        for label, icon in rows:
            QListWidgetItem(QIcon.fromTheme(icon), label, s)
    s.setCurrentRow(1)
    return s


def form(parent, title, fields):
    d = QDialog(parent)
    d.setWindowTitle(title)
    layout = QFormLayout(d)
    d.setMinimumWidth(406)
    widgets = {}
    for key, value in fields.items():
        widget = value if isinstance(value, QWidget) else QLineEdit(str(value))
        widget.setAccessibleName(key)
        widgets[key] = widget
        layout.addRow(key, widget)
    buttons = QDialogButtonBox(
        QDialogButtonBox.StandardButton.Save | QDialogButtonBox.StandardButton.Cancel
    )
    buttons.accepted.connect(d.accept)
    buttons.rejected.connect(d.reject)
    layout.addRow(buttons)
    if d.exec():
        # Copy each value before Qt destroys the dialog's child widgets.
        values = {}
        for key, widget in widgets.items():
            if isinstance(widget, QDateTimeEdit):
                values[key] = widget.dateTime().toPyDateTime()
            elif isinstance(widget, QComboBox):
                values[key] = widget.currentText()
            elif isinstance(widget, QPlainTextEdit):
                values[key] = widget.toPlainText()
            else:
                values[key] = widget.text().strip()
        return values


def launch(mode, path=""):
    args = [mode] + ([str(path)] if path else [])
    return QProcess.startDetached(str(Path.home() / ".local/bin/glacier-suite"), args)


class Window(QMainWindow):
    def __init__(self, name, width=880, height=530):
        super().__init__()
        self.resize(width, height)
        self.setWindowTitle(name)
        self.bar = self.addToolBar("Toolbar")
        self.bar.setMovable(False)
        self.bar.setFloatable(False)
        self.bar.setContentsMargins(5, 4, 5, 4)
        self.menu = self.menuBar().addMenu("&File")
        self.view = self.menuBar().addMenu("&View")
        window = self.menuBar().addMenu("&Window")
        minimize = window.addAction("Minimize", self.showMinimized)
        minimize.setShortcut(QKeySequence("Ctrl+M"))
        window.addAction("Zoom", lambda: self.showNormal() if self.isMaximized() else self.showMaximized())
        self.close_action = QAction("Close Window", self)
        self.close_action.setShortcut(QKeySequence.StandardKey.Close)
        self.close_action.triggered.connect(self.close)
        self.menu.addAction(self.close_action)
        self.status = QLabel()
        self.status.setTextFormat(Qt.TextFormat.PlainText)
        self.status.setAlignment(CENTER)
        self.statusBar().addWidget(self.status, 1)
        self.job = None

    def button(self, label, fn, shortcut="", icon="", menu=None):
        a = QAction(label, self)
        if shortcut:
            a.setShortcut(QKeySequence(shortcut))
        a.triggered.connect(lambda checked=False: fn())
        if menu:
            menu.addAction(a)
        else:
            self.menu.insertAction(self.close_action, a)
        b = QToolButton()
        b.setDefaultAction(a)
        b.setAccessibleName(label)
        b.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        b.setToolTip(label + ("  " + shortcut if shortcut else ""))
        if icon and QIcon.hasThemeIcon(icon):
            a.setIcon(QIcon.fromTheme(icon))
            b.setIconSize(QSize(17, 17))
            b.setFixedSize(33, 24)
        else:
            b.setToolButtonStyle(Qt.ToolButtonStyle.ToolButtonTextOnly)
            b.setFixedSize(max(32, b.fontMetrics().horizontalAdvance(label) + 18), max(24, b.fontMetrics().height() + 6))
        b.setProperty("segment", True)
        self.bar.addWidget(b)
        return b

    def space(self):
        spacer = QWidget()
        spacer.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Preferred)
        self.bar.addWidget(spacer)

    def search(self, fn):
        self.space()
        f = QLineEdit()
        f.setPlaceholderText("Search")
        f.setAccessibleName("Search")
        f.setProperty("search", True)
        f.setClearButtonEnabled(True)
        f.addAction(QIcon.fromTheme("edit-find"), QLineEdit.ActionPosition.LeadingPosition)
        f.setFixedSize(174, 24)
        f.textChanged.connect(fn)
        self.bar.addWidget(f)
        a = self.view.addAction("Search")
        a.setShortcut(QKeySequence.StandardKey.Find)
        a.triggered.connect(lambda: (f.setFocus(), f.selectAll()))
        return f

    def split(self, *widgets, sizes):
        s = QSplitter()
        s.setHandleWidth(1)
        for w in widgets:
            s.addWidget(w)
        s.setSizes(sizes)
        self.setCentralWidget(s)
        return s

    def warn(self, message):
        box = QMessageBox(self)
        box.setTextFormat(Qt.TextFormat.PlainText)
        box.setWindowTitle(self.windowTitle())
        box.setText(str(message)[:800])
        box.exec()

    def confirm(self, text):
        dialog = QMessageBox(self)
        dialog.setTextFormat(Qt.TextFormat.PlainText)
        dialog.setWindowTitle(self.windowTitle())
        dialog.setText(text)
        dialog.setStandardButtons(QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.Cancel)
        dialog.setDefaultButton(QMessageBox.StandardButton.Cancel)
        return dialog.exec() == QMessageBox.StandardButton.Yes

    def work(self, fn, done, message):
        if self.job is not None:
            return
        self.job = Task(self)
        self.job.fn = fn
        self.job.success.connect(done)
        self.job.failure.connect(self.failed)
        self.job.finished.connect(self.finished)
        self.status.setText(message)
        self.bar.setEnabled(False)
        self.menuBar().setEnabled(False)
        self.job.start()

    def failed(self, text):
        self.status.setText("Operation failed")
        self.warn(text)

    def finished(self):
        self.job.deleteLater()
        self.job = None
        self.bar.setEnabled(True)
        self.menuBar().setEnabled(True)

    def closeEvent(self, event):
        if self.job is not None:
            event.ignore()
            self.statusBar().showMessage("Wait for the current operation to finish.", 3000)
        else:
            event.accept()
