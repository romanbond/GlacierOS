"""Local calendars and contact cards, with iCalendar and vCard exchange."""

import calendar
from datetime import date, datetime, timedelta, time
import icalendar
import vobject
from common import *
from PyQt6.QtCore import QDateTime, QDate, QSaveFile, QIODevice
from PyQt6.QtGui import QShortcut


def save_as(parent, name, data):
    path, _ = QFileDialog.getSaveFileName(parent, "Export", name)
    if path:
        out = QSaveFile(path)
        if (
            not out.open(QIODevice.OpenModeFlag.WriteOnly)
            or out.write(data) != len(data)
            or not out.commit()
        ):
            parent.warn(out.errorString())


def event_date(d):
    if isinstance(d, datetime):
        return (d.astimezone() if d.tzinfo else d).replace(tzinfo=None)
    return datetime.combine(d, time.min)


def import_events(data):
    events = []
    for event in icalendar.Calendar.from_ical(data).walk("VEVENT"):
        start = event_date(event.decoded("DTSTART"))
        end = event_date(event.decoded("DTEND")) if "DTEND" in event else start + timedelta(hours=1)
        events.append(
            dict(
                title=str(event.get("summary", "Untitled")),
                start=start.isoformat(),
                end=end.isoformat(),
                notes=str(event.get("description", "")),
                group="Home",
            )
        )
    return events


def export_events(items):
    c = icalendar.Calendar()
    c.add("version", "2.0")
    c.add("prodid", "-//Glacier//Calendar//EN")
    for key, item in items:
        e = icalendar.Event()
        e.add("uid", key + "@glacier.local")
        e.add("dtstamp", datetime.now().astimezone())
        e.add("summary", item["title"])
        e.add("description", item["notes"])
        for name in ["start", "end"]:
            e.add("dt" + name, datetime.fromisoformat(item[name]))
        c.add_component(e)
    return c.to_ical()


class Calendar(Window):
    def __init__(self):
        super().__init__("Calendar", 960, 615)
        self.events = Store("events")
        self.day = date.today()
        self.button("New Event", self.edit, "Ctrl+N")
        self.button("Today", self.today, "Ctrl+T")
        self.button("◀", lambda: self.month(-1), "Ctrl+Left")
        self.button("▶", lambda: self.month(1), "Ctrl+Right")
        self.caption = QLabel()
        self.caption.setStyleSheet("font-size:17px;font-weight:bold;padding-left:16px")
        self.bar.addWidget(self.caption)
        self.filter = self.search(self.refresh)
        self.menu.addAction("Import Calendar…", self.import_file)
        self.menu.addAction(
            "Export All…", lambda: save_as(self, "Calendar.ics", export_events(self.events.all()))
        )
        self.menu.addAction("Remove Event…", self.remove)
        self.groups = sidebar(
            [
                (
                    "Calendars",
                    [
                        ("All Calendars", "view-calendar"),
                        ("Home", "user-home"),
                        ("Work", "folder-documents"),
                        ("Personal", "emblem-favorite"),
                    ],
                )
            ]
        )
        left = QSplitter(VERTICAL)
        left.addWidget(self.groups)
        self.mini = QCalendarWidget()
        self.mini.setVerticalHeaderFormat(QCalendarWidget.VerticalHeaderFormat.NoVerticalHeader)
        self.mini.setGridVisible(False)
        self.mini.setFixedHeight(174)
        self.mini.setStyleSheet("font-size:11px;")
        self.mini.clicked.connect(lambda d: self.choose(d.toPyDate()))
        left.addWidget(self.mini)
        self.grid = QTableWidget(6, 7)
        self.grid.verticalHeader().hide()
        self.grid.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        self.grid.verticalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
        self.grid.setHorizontalHeaderLabels(["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"])
        self.grid.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
        self.grid.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        self.grid.setStyleSheet(
            "QTableWidget{gridline-color:#c3c7cd;font-size:12px;selection-background-color:#c3ddff;selection-color:#11274a;}"
        )
        self.grid.cellClicked.connect(self.cell)
        self.grid.cellDoubleClicked.connect(lambda *_: self.edit())
        self.agenda = table(["Start", "Event", "Calendar"])
        self.agenda.setColumnWidth(0, 165)
        self.agenda.setColumnWidth(1, 350)
        self.agenda.itemDoubleClicked.connect(lambda row, _: self.edit(row.data(0, USER)))
        right = QSplitter(VERTICAL)
        right.addWidget(self.grid)
        right.addWidget(self.agenda)
        right.setSizes([422, 115])
        self.split(left, right, sizes=[206, 754])
        self.groups.currentRowChanged.connect(self.refresh)
        self.refresh()

    def cell(self, r, c):
        self.day = self.grid.item(r, c).data(USER)
        self.mini.setSelectedDate(QDate(self.day))
        self.populate()

    def choose(self, d):
        self.day = d
        self.refresh()

    def today(self):
        self.choose(date.today())

    def month(self, n):
        self.choose(QDate(self.day).addMonths(n).toPyDate())

    def refresh(self, *_):
        self.mini.setSelectedDate(QDate(self.day))
        self.caption.setText(self.day.strftime("%B %Y"))
        self.rows = sorted(
            (
                (k, e)
                for k, e in self.events.all()
                if self.filter.text().casefold() in (e["title"] + " " + e["notes"]).casefold()
                and self.groups.currentItem().text() in ("All Calendars", e["group"])
            ),
            key=lambda pair: pair[1]["start"],
        )
        first = self.day.replace(day=1)
        start = first - timedelta(days=(first.weekday() + 1) % 7)
        for i in range(42):
            d = start + timedelta(days=i)
            titles = [e["title"] for _, e in self.rows if e["start"][:10] == str(d)]
            cell = QTableWidgetItem("\n".join([str(d.day)] + titles[:2]))
            cell.setData(USER, d)
            cell.setTextAlignment(Qt.AlignmentFlag.AlignTop | Qt.AlignmentFlag.AlignLeft)
            cell.setToolTip("\n".join(titles))
            if d.month != self.day.month:
                cell.setForeground(QColor("#999999"))
            if d.weekday() >= 5:
                cell.setBackground(QColor("#f4f6fa"))
            if titles:
                cell.setForeground(QColor("#20549e"))
            if d == date.today():
                cell.setBackground(QColor("#ffedc7"))
                font = cell.font()
                font.setBold(True)
                cell.setFont(font)
            self.grid.setItem(i // 7, i % 7, cell)
            if d == self.day:
                self.grid.setCurrentCell(i // 7, i % 7)
        self.populate()

    def populate(self):
        self.agenda.clear()
        for key, e in self.rows:
            if not self.filter.text() and e["start"][:10] != str(self.day):
                continue
            row = QTreeWidgetItem(
                self.agenda, [e["start"][:16].replace("T", "  "), e["title"], e["group"]]
            )
            row.setData(0, USER, key)
        self.status.setText(
            self.day.strftime("%A, %B %d, %Y") + "   •   Double-click a date to add an event"
        )

    def edit(self, key=None):
        e = self.events.get(key, {})
        dt = datetime.combine(self.day, time(9))
        start = QDateTimeEdit(QDateTime(datetime.fromisoformat(e["start"]) if e else dt))
        end = QDateTimeEdit(
            QDateTime(datetime.fromisoformat(e["end"]) if e else dt + timedelta(hours=1))
        )
        for w in [start, end]:
            w.setCalendarPopup(True)
            w.setDisplayFormat("ddd MMM d, yyyy   hh:mm AP")
        groups = QComboBox()
        groups.addItems(["Home", "Work", "Personal"])
        groups.setCurrentText(e.get("group", self.groups.currentItem().text()))
        notes = QPlainTextEdit(e.get("notes", ""))
        notes.setFixedHeight(85)
        values = form(
            self,
            "Event",
            {
                "Title": e.get("title", ""),
                "Starts": start,
                "Ends": end,
                "Calendar": groups,
                "Notes": notes,
            },
        )
        if not values:
            return
        a, b = values["Starts"], values["Ends"]
        if not values["Title"] or b <= a:
            return self.warn("Enter a title and an end time after the start.")
        self.events.put(
            dict(
                title=values["Title"],
                start=a.isoformat(),
                end=b.isoformat(),
                notes=values["Notes"],
                group=values["Calendar"],
            ),
            key,
        )
        self.choose(a.date())

    def remove(self):
        row = self.agenda.currentItem()
        if row and self.confirm("Remove this event from Calendar?"):
            self.events.remove(row.data(0, USER))
            self.refresh()

    def import_file(self):
        name, _ = QFileDialog.getOpenFileName(self, "Import Calendar", "", "iCalendar (*.ics)")
        if name:
            self.open_path(name)

    def open_path(self, name):
        try:
            events = import_events(Path(name).read_bytes())
            if events and self.confirm(f"Import {len(events)} events into Home?"):
                for e in events:
                    self.events.put(e)
                self.choose(date.fromisoformat(events[0]["start"][:10]))
        except Exception as e:
            self.warn(e)


FIELDS = {
    "Name": "fn",
    "Company": "org",
    "Email": "email",
    "Phone": "tel",
    "Address": "label",
    "Notes": "note",
}


def read_cards(data):
    result = []
    for v in vobject.readComponents(data):
        fields = {}
        for label, key in FIELDS.items():
            value = getattr(getattr(v, key, None), "value", "")
            fields[label] = " ".join(map(str, value)) if isinstance(value, list) else str(value)
        if fields["Name"]:
            result.append(fields)
    return result


def write_card(info):
    obj = vobject.vCard()
    obj.add("n").value = vobject.vcard.Name(given=info["Name"])
    for label, key in FIELDS.items():
        value = info.get(label, "")
        if value:
            obj.add(key).value = [value] if key == "org" else value
    return obj.serialize()


class Contacts(Window):
    def __init__(self):
        super().__init__("Contacts", 848, 473)
        self.cards = Store("contacts")
        self.button("New Card", self.edit, "Ctrl+N")
        self.button("Edit", self.change, "Ctrl+E")
        self.button("Email", self.email)
        self.button("Export…", self.export)
        self.menu.addAction("Import vCards…", self.import_file)
        self.menu.addAction("Remove Card…", self.remove)
        self.filter = self.search(self.refresh)
        self.groups = sidebar(
            [
                (
                    "Groups",
                    [
                        ("All Contacts", "system-users"),
                        ("Friends", "user-identity"),
                        ("Family", "user-home"),
                        ("Work", "folder-documents"),
                    ],
                )
            ]
        )
        self.people = QListWidget()
        self.people.setAlternatingRowColors(True)
        self.people.setStyleSheet("QListWidget::item{padding:5px}")
        self.card = QTextBrowser()
        self.card.setStyleSheet("background:#fffef9;padding:15px;border:0;")
        self.split(self.groups, self.people, self.card, sizes=[163, 212, 473])
        self.groups.currentRowChanged.connect(self.refresh)
        self.people.currentRowChanged.connect(self.show_card)
        self.people.itemDoubleClicked.connect(lambda *_: self.change())
        self.refresh()

    def refresh(self, *_):
        self.people.clear()
        self.card.setPlainText("Use New Card to add a contact.")
        for key, c in sorted(self.cards.all(), key=lambda pair: pair[1]["Name"].casefold()):
            if self.groups.currentItem().text() not in ("All Contacts", c.get("Group")):
                continue
            if self.filter.text().casefold() not in " ".join(c.values()).casefold():
                continue
            row = QListWidgetItem(c["Name"], self.people)
            row.setData(USER, key)
        self.people.setCurrentRow(0)
        self.status.setText(quantity(self.people.count(), "contact"))

    def key(self):
        r = self.people.currentItem()
        return r.data(USER) if r else None

    def show_card(self, *_):
        import html

        c = self.cards.get(self.key())
        if not c:
            return
        parts = ["<h1>" + html.escape(c["Name"]) + '</h1><hr><table cellspacing="10">']
        for label, value in c.items():
            if label != "Name" and value:
                parts.append(
                    '<tr><td align="right" style="color:#60728d">'
                    + label
                    + "</td><td>"
                    + html.escape(value)
                    + "</td></tr>"
                )
        self.card.setHtml("".join(parts) + "</table>")

    def edit(self, key=None):
        c = self.cards.get(key, {})
        group = QComboBox()
        group.addItems(["Friends", "Family", "Work"])
        group.setCurrentText(c.get("Group", self.groups.currentItem().text()))
        values = form(self, "Contact", {**{k: c.get(k, "") for k in FIELDS}, "Group": group})
        if not values:
            return
        if not values["Name"]:
            return self.warn("Enter a name.")
        key = self.cards.put(values, key)
        self.refresh()
        for i in range(self.people.count()):
            if self.people.item(i).data(USER) == key:
                self.people.setCurrentRow(i)

    def change(self):
        if self.key():
            self.edit(self.key())

    def email(self):
        from urllib.parse import quote

        c = self.cards.get(self.key())
        if c and c.get("Email"):
            launch("mail", "mailto:" + quote(c["Email"], safe="@"))

    def remove(self):
        if self.key() and self.confirm("Remove this contact?"):
            self.cards.remove(self.key())
            self.refresh()

    def export(self):
        if self.key():
            save_as(self, "Contact.vcf", write_card(self.cards.get(self.key())).encode())

    def import_file(self):
        name, _ = QFileDialog.getOpenFileName(self, "Import Contacts", "", "vCard (*.vcf)")
        if name:
            self.open_path(name)

    def open_path(self, name):
        try:
            cards = read_cards(Path(name).read_text())
            if cards and self.confirm(f"Import {len(cards)} cards into Contacts?"):
                for c in cards:
                    self.cards.put(dict(c, Group="Friends"))
                self.refresh()
        except Exception as e:
            self.warn(e)
