"""Run against the installed suite, with isolated user storage and synthetic records."""

from pathlib import Path
import os
import secrets
import sys
import tempfile
import time
import wave

source = Path.home() / ".local/lib/glacier-suite"
sys.path.insert(0, str(source))
temp = tempfile.TemporaryDirectory()
root = Path(temp.name)
os.environ.update(
    HOME=str(root),
    XDG_DATA_HOME=str(root / "data"),
    XDG_CONFIG_HOME=str(root / "config"),
    XDG_CACHE_HOME=str(root / "cache"),
    QT_QPA_PLATFORM="offscreen",
)
from common import *
from main import APPS
from organizer import Calendar, Contacts, import_events, export_events, read_cards, write_card
from mailbox_ui import Mail, decode, outgoing, receive, deliver
from unittest.mock import patch
from media import Music, Photos, scan
from utilities import DiskUtility, ActivityMonitor
from backup import Vault, Backup
from PyQt6.QtMultimedia import QMediaPlayer
from PyQt6.QtTest import QTest

app = QApplication([])
output = Path(sys.argv[1])
output.mkdir(exist_ok=True, parents=True)


def capture(window, name):
    window.show()
    QTest.qWait(100)
    assert window.grab().save(str(output / (name + ".png")))
    window.hide()


def wait(test, seconds=7):
    limit = time.monotonic() + seconds
    while time.monotonic() < limit:
        app.processEvents()
        if test():
            return
        QTest.qWait(25)
    raise AssertionError("Timed out waiting for desktop operation")


for key in APPS:
    assert QIcon(str(source / "icons" / (key + ".svg"))).pixmap(48, 48).width() == 48
print("Nine application icons loaded")
mail = Mail()
record = {
    "to": "reader@example.invalid",
    "subject": "Field notes",
    "body": "Please review the local trail map.",
}
msg = outgoing({"Address": "guide@example.invalid"}, record)
eml = root / "notes.eml"
eml.write_bytes(msg.as_bytes())
assert decode(eml.read_bytes())["subject"] == record["subject"]
account = dict(Address="guide@example.invalid", Incoming="imap.example.invalid", Outgoing="smtp.example.invalid")
with patch("mailbox_ui.imaplib.IMAP4_SSL") as imap, patch("mailbox_ui.smtplib.SMTP_SSL") as smtp:
    mailbox = imap.return_value.__enter__.return_value
    mailbox.select.return_value = ("OK", [b"1"])
    mailbox.response.return_value = ("UIDVALIDITY", [b"1"])
    mailbox.uid.side_effect = [("OK", [b"26"]), ("OK", [(b"data", eml.read_bytes())])]
    relay = smtp.return_value.__enter__.return_value
    relay.send_message.return_value = {}
    assert receive(account, "simulation")[0][1]["subject"] == "Field notes"
    mailbox.select.assert_called_once_with("INBOX", readonly=True)
    deliver(account, "simulation", msg)
    relay.send_message.assert_called_once_with(msg)
print("Simulated IMAP and SMTP passed")
mail.open_path(str(eml))
assert "trail map" in mail.reader.toPlainText()
mail.trash()
assert not mail.rows.topLevelItemCount()
mail.folders.setCurrentRow(4)
mail.trash()
mail.folders.setCurrentRow(1)
assert mail.rows.topLevelItemCount() == 1


def save_draft():
    d = app.activeModalWidget()
    assert isinstance(d, QDialog)
    d.findChildren(QLineEdit)[0].setText("reader@example.invalid")
    d.findChildren(QLineEdit)[1].setText("Draft")
    d.findChild(QPlainTextEdit).setPlainText("Local draft")
    d.accept()


QTimer.singleShot(100, save_draft)
mail.compose()
assert mail.folder() == "Drafts" and "Local draft" in mail.reader.toPlainText()
mail.folders.setCurrentRow(1)
capture(mail, "mail")
print("Mail import, composition, local Trash and restore passed without network access")

cal = Calendar()
event = dict(
    title="Hike",
    group="Home",
    start=str(cal.day) + "T09:30:00",
    end=str(cal.day) + "T11:00:00",
    notes="Meet at the trailhead",
)
cal.events.put(event)
cal.refresh()
assert cal.agenda.topLevelItemCount() == 1
assert import_events(export_events(cal.events.all())) == [event]
cal.month(1)
cal.today()


def save_record():
    dialog = app.activeModalWidget()
    assert isinstance(dialog, QDialog)
    dialog.findChild(QLineEdit).setText("Test record")
    dialog.accept()


QTimer.singleShot(100, save_record)
cal.edit()
assert len(cal.events.all()) == 2
capture(cal, "calendar")
person = {
    "Name": "Alex Rivera",
    "Email": "alex@example.invalid",
    "Company": "Glacier Field Office",
    "Phone": "555-0100",
}
contacts = Contacts()
card = read_cards(write_card(person))[0]
assert all(card[k] == v for k, v in person.items())
contacts.cards.put(dict(card, Group="Work"))
contacts.refresh()
assert contacts.people.count() == 1
contacts.filter.setText("nonexistent")
assert contacts.people.count() == 0
contacts.filter.clear()
capture(contacts, "contacts")
QTimer.singleShot(100, save_record)
contacts.edit()
assert contacts.people.count() == 2
print("Calendar and Contacts selection, filtering and interchange passed")

music = Music()
clip = root / "Silence.wav"
with wave.open(str(clip), "wb") as wav:
    wav.setparams((1, 2, 8000, 0, "NONE", "NONE"))
    wav.writeframes(bytes(32000))
music.output.setMuted(True)
music.open_path(str(clip))
wait(lambda: music.player.duration() > 0)
assert music.player.duration() == 2000
wait(lambda: music.player.position() > 0)
music.player.pause()
music.tag("Favorites")
music.groups.setCurrentRow(2)
assert music.items.topLevelItemCount() == 1
capture(music, "music")
music.player.play()
wait(lambda: music.player.mediaStatus() == QMediaPlayer.MediaStatus.EndOfMedia)
photos = Photos()
image = root / "Lake.png"
pix = QPixmap(240, 120)
pix.fill(QColor("#3268b6"))
assert pix.save(str(image))
photos.add([str(image)])
wait(lambda: photos.job is None and photos.cursor_index == 1)
photos.items.setCurrentRow(0)
photos.tag("Favorites")
photos.groups.setCurrentRow(2)
assert photos.items.count() == 1
photos.slideshow()
assert not photos.canvas.pixmap().isNull()
photos.library()
wait(lambda: not photos.loader.isActive())
assert not photos.items.item(0).icon().pixmap(112, 112).isNull()
photos.statusBar().clearMessage()
capture(photos, "photos")
print("Silent WAV playback, favorites, photo indexing and slideshow passed")

monitor = ActivityMonitor()
monitor.filter.setText(str(os.getpid()))
assert monitor.items.topLevelItemCount() >= 1
monitor.filter.clear()
for i in range(5):
    monitor.tabs.setCurrentIndex(i)
monitor.tabs.setCurrentIndex(0)
assert monitor.plot.samples
monitor.timer.stop()
disk = DiskUtility()
assert disk.root and disk.root.data(0, USER)["mountpoint"] == "/"
assert disk.tree.topLevelItemCount() >= 1
print("Activity sampling, filters and startup volume inspection passed")

folder = root / "Documents"
folder.mkdir()
file = folder / "notes.txt"
file.write_text("First revision\n")
vault = Vault(root, secrets.token_urlsafe(30))
one = vault.create(folder)
file.write_text("Second revision\n")
two = vault.create(folder)
assert one != two and len(vault.list()) == 2
vault.verify()
restored = vault.restore(one, root)
assert (restored / "Documents/notes.txt").read_text() == "First revision\n"
assert file.read_text() == "Second revision\n"
try:
    vault.create(root)
except ValueError:
    pass
else:
    raise AssertionError("The source contains the repository")
backup = Backup()
assert backup.items.topLevelItemCount() == 0
print("Two encrypted archives verified. Restore preserved the newer original.")
