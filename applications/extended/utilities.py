"""Read system metrics without elevated permissions."""

import os
import json
import subprocess
import psutil
import hashlib
from collections import deque
from common import *


def size(n):
    for unit in ("B", "KB", "MB", "GB", "TB", "PB"):
        if abs(n) < 1024:
            return f"{n:.1f} {unit}"
        n /= 1024
    return f"{n:.1f} EB"


class Sample(QTreeWidgetItem):
    def __lt__(self, other):
        i = self.treeWidget().sortColumn()
        return self.data(i, USER) < other.data(i, USER)


class Plot(QWidget):
    def __init__(self):
        super().__init__()
        self.setMinimumSize(230, 99)
        self.samples = deque(maxlen=108)
        self.color = "#77e576"
        self.setAccessibleName("Recent activity")

    def paintEvent(self, event):
        p = QPainter(self)
        p.fillRect(self.rect(), QColor("#101519"))
        p.setPen(QColor("#273b36"))
        for x in range(0, self.width(), 16):
            p.drawLine(x, 0, x, self.height())
        for y in range(0, self.height(), 15):
            p.drawLine(0, y, self.width(), y)
        p.setPen(QPen(QColor(self.color), 2))
        prev = None
        for i, value in enumerate(reversed(self.samples)):
            pt = (int(self.width() * (1 - i / 107)), int((self.height() - 4) * (1 - value) + 2))
            if prev:
                p.drawLine(*prev, *pt)
            prev = pt


class ActivityMonitor(Window):
    def __init__(self):
        super().__init__("Activity Monitor", 845, 533)
        self.button("Inspect", self.inspect, "Ctrl+I")
        self.button("Quit Process…", self.quit_process)
        self.button("Refresh", self.sample, "Ctrl+R")
        self.scope = QComboBox()
        self.scope.setAccessibleName("Process scope")
        self.scope.addItems(["All Processes", "My Processes"])
        self.bar.addWidget(self.scope)
        self.filter = self.search(self.render)
        self.items = table(["PID", "Process Name", "% CPU", "Threads", "Real Memory", "User"])
        for n, width in enumerate([72, 255, 90, 85, 140]):
            self.items.setColumnWidth(n, width)
        self.items.setSortingEnabled(True)
        self.items.sortItems(2, Qt.SortOrder.DescendingOrder)
        self.items.itemDoubleClicked.connect(self.inspect)
        center = QWidget()
        v = QVBoxLayout(center)
        v.setContentsMargins(0, 0, 0, 0)
        v.addWidget(self.items, 1)
        self.tabs = QTabBar()
        for name in ["CPU", "System Memory", "Disk Activity", "Disk Usage", "Network"]:
            self.tabs.addTab(name)
        v.addWidget(self.tabs)
        strip = QHBoxLayout()
        self.detail = QLabel()
        self.detail.setMargin(14)
        self.detail.setMinimumWidth(306)
        self.plot = Plot()
        strip.addWidget(self.detail)
        strip.addWidget(self.plot, 1)
        v.addLayout(strip)
        self.setCentralWidget(center)
        self.tabs.currentChanged.connect(self.switch)
        self.scope.currentIndexChanged.connect(self.render)
        self.last = None
        self.samples = []
        self.sample()
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.sample)
        self.timer.start(2000)

    def changeEvent(self, event):
        from PyQt6.QtCore import QEvent

        super().changeEvent(event)
        if event.type() == QEvent.Type.WindowStateChange and hasattr(self, "timer"):
            if self.isMinimized():
                self.timer.stop()
            elif not self.timer.isActive():
                self.last = None
                self.sample()
                self.timer.start()

    def switch(self, *_):
        self.plot.samples.clear()
        self.sample()

    def sample(self):
        import time

        rows = []
        for p in psutil.process_iter():
            try:
                with p.oneshot():
                    rows.append(
                        (
                            p.pid,
                            p.name(),
                            p.cpu_percent(),
                            p.num_threads(),
                            p.memory_info().rss,
                            p.username(),
                            p.create_time(),
                        )
                    )
            except psutil.Error:
                continue
        self.samples = rows
        self.render()
        cpu = psutil.cpu_times_percent()
        mem = psutil.virtual_memory()
        disk = psutil.disk_usage("/")
        io = psutil.disk_io_counters()
        net = psutil.net_io_counters()
        now = (
            time.monotonic(),
            io.read_bytes if io else 0,
            io.write_bytes if io else 0,
            net.bytes_recv,
            net.bytes_sent,
        )
        last = self.last or now
        rate = [max(0, (now[i] - last[i]) / max(0.001, now[0] - last[0])) for i in range(1, 5)]
        self.last = now
        value, text, color = [
            (
                1 - cpu.idle / 100,
                f"User     {cpu.user}%\nSystem     {cpu.system}%\nIdle     {cpu.idle}%",
                "#73df70",
            ),
            (
                mem.percent / 100,
                f"Physical memory     {size(mem.total)}\nUsed     {size(mem.used)}\nAvailable     {size(mem.available)}",
                "#47bbff",
            ),
            (
                min(1, sum(rate[:2]) / 104857600),
                f"Read     {size(rate[0])}/s\nWritten     {size(rate[1])}/s\nGraph maximum     100 MB/s",
                "#fe9957",
            ),
            (
                disk.percent / 100,
                f"Startup disk     {size(disk.total)}\nUsed     {size(disk.used)}\nFree     {size(disk.free)}",
                "#64b2f9",
            ),
            (
                min(1, sum(rate[2:]) / 10485760),
                f"Received     {size(rate[2])}/s\nSent     {size(rate[3])}/s\nGraph maximum     10 MB/s",
                "#ffcb62",
            ),
        ][self.tabs.currentIndex()]
        self.detail.setText(text)
        self.plot.color = color
        self.plot.samples.append(value)
        self.plot.update()

    def render(self, *_):
        current = self.items.currentItem()
        selected = current.data(0, USER) if current else None
        self.items.setUpdatesEnabled(False)
        self.items.setSortingEnabled(False)
        self.items.clear()
        owner = psutil.Process().username() if self.scope.currentIndex() else None
        key = self.filter.text().casefold()
        for row in self.samples:
            pid, name, cpu, threads, mem, user, created = row
            if owner is not None and user != owner:
                continue
            if key not in f"{name} {user} {pid}".casefold():
                continue
            item = Sample(self.items, [str(pid), name, f"{cpu:.1f}", str(threads), size(mem), user])
            for i, value in enumerate(row[:6]):
                item.setData(i, USER, value)
            item.setData(0, int(USER) + 1, created)
            if selected == pid:
                self.items.setCurrentItem(item)
        self.items.setSortingEnabled(True)
        self.items.setUpdatesEnabled(True)
        self.status.setText(
            f"{self.items.topLevelItemCount()} processes     •     Updates every 2 seconds"
        )

    def process(self):
        row = self.items.currentItem()
        if row:
            p = psutil.Process(row.data(0, USER))
            if p.create_time() == row.data(0, int(USER) + 1):
                return p

    def inspect(self, *_):
        try:
            p = self.process()
            if p:
                self.warn(
                    f"{p.name()}   ({p.pid})\n\nUser    {p.username()}\nParent    {p.ppid()}\nStatus    {p.status()}\nThreads    {p.num_threads()}\nMemory    {size(p.memory_info().rss)}"
                )
        except psutil.Error as e:
            self.warn(e)

    def quit_process(self):
        try:
            p = self.process()
            if not p:
                return
            if p.uids().real != os.getuid() or p.pid == os.getpid():
                return self.warn("Select another process that you own.")
            if self.confirm(f"Ask {p.name()} ({p.pid}) to quit? Unsaved changes may be lost."):
                p.terminate()
        except psutil.Error as e:
            self.warn(e)


def devices():
    query = [
        "/usr/bin/lsblk",
        "--json",
        "--bytes",
        "-o",
        "NAME,PATH,SIZE,FSTYPE,TYPE,RM,RO,MOUNTPOINT,LABEL,MODEL,UUID,TRAN",
    ]
    return json.loads(subprocess.check_output(query, timeout=6))["blockdevices"]


class DiskUtility(Window):
    def __init__(self):
        super().__init__("Disk Utility", 855, 507)
        self.button("Refresh", self.refresh, "Ctrl+R")
        self.button("Open Volume", self.open_disk)
        self.button("Image Checksum…", self.digest)
        self.button("Manage Disks…", self.manage)
        self.tree = QTreeWidget()
        self.tree.setHeaderHidden(True)
        self.tree.setStyleSheet(
            "QTreeWidget {background:#dce6ef;border:none;} QTreeWidget::item{height:28px;}"
        )
        page = QWidget()
        v = QVBoxLayout(page)
        v.setContentsMargins(22, 14, 22, 16)
        self.head = QLabel()
        self.head.setTextFormat(Qt.TextFormat.PlainText)
        self.head.setStyleSheet("font-size:19px;font-weight:bold;")
        v.addWidget(self.head)
        self.bargraph = QProgressBar()
        v.addWidget(self.bargraph)
        self.details = QPlainTextEdit()
        self.details.setReadOnly(True)
        self.details.setStyleSheet(
            "background:#f9f9f9;border:1px solid #aaa;padding:9px;font:13px 'DejaVu Sans Mono';"
        )
        v.addWidget(self.details)
        self.split(self.tree, page, sizes=[255, 600])
        self.tree.currentItemChanged.connect(self.show_info)
        self.refresh()

    def refresh(self):
        def add(parent, d):
            title = (d["label"] or d["model"] or d["path"]).strip()
            row = QTreeWidgetItem(parent, [title + "   " + size(d["size"])])
            row.setIcon(
                0, QIcon.fromTheme("drive-harddisk" if d["type"] == "disk" else "drive-removable-media")
            )
            row.setData(0, USER, d)
            for child in d.get("children", []):
                add(row, child)
            if d["mountpoint"] == "/":
                self.root = row

        self.root = None
        self.tree.clear()
        try:
            for disk in devices():
                add(self.tree, disk)
            self.tree.expandAll()
            self.tree.setCurrentItem(self.root or self.tree.topLevelItem(0))
        except Exception as exc:
            self.warn(exc)

    def show_info(self, row, *_):
        if not row:
            return
        d = row.data(0, USER)
        self.head.setText(d["label"] or d["model"] or d["path"])
        lines = [
            ("Device", d["path"]),
            ("Type", d["type"]),
            ("Connection", d["tran"]),
            ("File system", d["fstype"]),
            ("Mount point", d["mountpoint"]),
            ("Capacity", size(d["size"])),
            ("Read only", "Yes" if d["ro"] else "No"),
            ("Removable", "Yes" if d["rm"] else "No"),
            ("UUID", d["uuid"]),
        ]
        self.bargraph.hide()
        mount = d["mountpoint"]
        if mount and mount.startswith("/"):
            try:
                disk = psutil.disk_usage(mount)
                lines.extend([("Used", size(disk.used)), ("Available", size(disk.free))])
                self.bargraph.setValue(round(disk.percent))
                self.bargraph.setFormat("%p% used")
                self.bargraph.show()
            except OSError:
                pass
        self.details.setPlainText("\n\n".join(f"{k:15}{value}" for k, value in lines if value))
        self.status.setText("Volume information   •   Manage Disks opens GNOME Disks")

    def open_disk(self):
        if self.tree.currentItem():
            path = self.tree.currentItem().data(0, USER)["mountpoint"]
            if path and Path(path).is_dir():
                return launch_files(path)
        self.warn("Select a mounted volume.")

    def manage(self):
        if self.tree.currentItem():
            QProcess.startDetached(
                "/usr/bin/gnome-disks",
                ["--block-device", self.tree.currentItem().data(0, USER)["path"]],
            )

    def digest(self):
        path, _ = QFileDialog.getOpenFileName(self, "Select a disk image")
        if not path or not Path(path).is_file():
            return

        def read():
            with open(path, "rb") as f:
                return hashlib.file_digest(f, "sha256").hexdigest()

        self.work(
            read,
            lambda result: (self.status.setText("Checksum complete"), self.warn("SHA-256\n" + result)),
            "Reading image…",
        )


def launch_files(path):
    return QProcess.startDetached(str(Path.home() / ".local/bin/glacier-core"), ["files", str(path)])
