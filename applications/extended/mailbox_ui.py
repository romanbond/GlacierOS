"""Mail reads plain text only. It never fetches resources from a message."""

import email
import email.policy
from email.message import EmailMessage
from email.utils import formatdate, make_msgid, parseaddr
from email.parser import BytesParser
import imaplib
import smtplib
import ssl
from urllib.parse import urlparse, unquote, parse_qs
from common import *

LIMIT = 12 * 1024 * 1024


def decode(raw):
    if len(raw) > LIMIT:
        raise ValueError("The message exceeds 12 MiB.")
    msg = BytesParser(policy=email.policy.default).parsebytes(raw)
    body = msg.get_body(preferencelist=("plain", "html"))
    text = ""
    if body:
        try:
            text = body.get_content()
        except (LookupError, UnicodeError):
            text = body.get_payload(decode=True).decode("utf-8", "replace")
        if body.get_content_subtype() == "html":
            from html.parser import HTMLParser

            lines = []

            class Reader(HTMLParser):
                def handle_data(self, s):
                    lines.append(s)

            Reader().feed(text)
            text = " ".join(lines)
    return dict(
        folder="Inbox",
        sender=str(msg.get("From", "")),
        to=str(msg.get("To", "")),
        subject=str(msg.get("Subject", "")),
        date=str(msg.get("Date", "")),
        body=text,
        attachments=[a.get_filename() or "Attachment" for a in msg.iter_attachments()],
    )


def receive(account, password):
    results = []
    with imaplib.IMAP4_SSL(
        account["Incoming"], 993, ssl_context=ssl.create_default_context(), timeout=20
    ) as server:
        server.login(account["Address"], password)
        if server.select("INBOX", readonly=True)[0] != "OK":
            raise ValueError("Cannot open Inbox.")
        code, items = server.uid("search", None, "ALL")
        if code != "OK":
            raise ValueError("Mailbox search failed.")
        validity = server.response("UIDVALIDITY")[1][0]
        for uid in items[0].split()[-50:]:
            code, data = server.uid("fetch", uid, "(BODY.PEEK[]<0.12582913>)")
            if code != "OK" or not data or not isinstance(data[0], tuple):
                continue
            key = f"{account['Address']}:{validity}:{uid.decode()}"
            raw = data[0][1]
            if len(raw) <= LIMIT:
                results.append((key, decode(raw)))
    return results


def outgoing(account, record):
    message = EmailMessage()
    message["From"] = account["Address"]
    message["To"] = record["to"]
    message["Subject"] = record["subject"]
    message["Date"] = formatdate(localtime=True)
    message["Message-ID"] = make_msgid()
    message.set_content(record["body"])
    return message


def deliver(account, password, message):
    with smtplib.SMTP_SSL(
        account["Outgoing"], 465, context=ssl.create_default_context(), timeout=25
    ) as server:
        server.login(account["Address"], password)
        if server.send_message(message):
            raise ValueError("A recipient refused delivery. Check before retrying.")


class Mail(Window):
    def __init__(self):
        super().__init__("Mail", 944, 592)
        self.letters = Store("mail")
        self.config = Store("mail-config")
        self.button("Get Mail", self.fetch, "Ctrl+Shift+N")
        self.button("New Message", self.compose, "Ctrl+N")
        self.bar.addSeparator()
        self.button("Reply", lambda: self.respond(False), "Ctrl+R")
        self.button("Forward", lambda: self.respond(True))
        self.button("Trash", self.trash, "Delete", "user-trash")
        self.button("Account…", self.setup)
        self.menu.addAction("Import Message…", self.import_file)
        self.filter = self.search(self.refresh)
        self.folders = sidebar(
            [
                (
                    "Mailboxes",
                    [
                        ("Inbox", "mail-folder-inbox"),
                        ("Drafts", "mail-draft"),
                        ("Sent", "mail-folder-sent"),
                        ("Trash", "user-trash"),
                    ],
                )
            ]
        )
        self.rows = table(["From", "Subject", "Date Received"])
        self.rows.setColumnWidth(0, 180)
        self.rows.setColumnWidth(1, 320)
        content = QSplitter(VERTICAL)
        content.addWidget(self.rows)
        self.reader = QPlainTextEdit()
        self.reader.setReadOnly(True)
        self.reader.setStyleSheet("background:white;border:none;padding:13px;font-size:14px;")
        content.addWidget(self.reader)
        content.setSizes([225, 300])
        self.split(self.folders, content, sizes=[164, 780])
        self.folders.currentRowChanged.connect(self.refresh)
        self.rows.currentItemChanged.connect(self.read)
        self.rows.itemDoubleClicked.connect(self.edit)
        self.refresh()

    def folder(self):
        return self.folders.currentItem().text()

    def refresh(self, *_):
        self.rows.clear()
        self.reader.clear()
        term = self.filter.text().casefold()
        folder = self.folder()
        self.rows.headerItem().setText(0, "To" if folder in ["Drafts", "Sent"] else "From")
        for key, m in self.letters.all():
            if m["folder"] != folder or term not in str(m).casefold():
                continue
            item = QTreeWidgetItem(
                self.rows,
                [
                    m["to"] if folder in ["Drafts", "Sent"] else m["sender"],
                    m["subject"] or "(No subject)",
                    m["date"],
                ],
            )
            item.setData(0, USER, key)
        count = self.rows.topLevelItemCount()
        if count:
            self.rows.setCurrentItem(self.rows.topLevelItem(0))
        else:
            self.reader.setPlaceholderText(
                "No messages here. Use Account to connect a mailbox, or import an .eml file."
            )
        self.status.setText(f"{folder}   •   " + quantity(count, "message"))

    def selected(self):
        row = self.rows.currentItem()
        if row:
            key = row.data(0, USER)
            return key, self.letters.get(key)
        return None, None

    def read(self, *_):
        key, m = self.selected()
        if not m:
            return
        files = ", ".join(m.get("attachments", []))
        self.reader.setPlainText(
            f"From    {m['sender']}\nTo         {m['to']}\nDate     {m['date']}\nSubject    {m['subject']}\n"
            + ("Attachments    " + files + "\n" if files else "")
            + "\n"
            + m["body"]
        )

    def setup(self):
        cfg = self.config.get("account", {})
        fields = form(
            self,
            "Mail Account",
            {
                "Email address": cfg.get("Address", ""),
                "IMAP server (TLS 993)": cfg.get("Incoming", ""),
                "SMTP server (TLS 465)": cfg.get("Outgoing", ""),
            },
        )
        if fields:
            address, imap, smtp = fields.values()
            if "@" not in address or not imap or not smtp:
                return self.warn("Enter an email address and both servers.")
            self.config.put({"Address": address, "Incoming": imap, "Outgoing": smtp}, "account")

    def credentials(self):
        account = self.config.get("account")
        if not account:
            self.setup()
            account = self.config.get("account")
        if not account:
            return None
        password, ok = QInputDialog.getText(
            self, "Mail", "App password for " + account["Address"], QLineEdit.EchoMode.Password
        )
        return (account, password) if ok and password else None

    def fetch(self):
        credentials = self.credentials()
        if not credentials:
            return

        def done(messages):
            for key, record in messages:
                if self.letters.get(key) is None:
                    self.letters.put(record, key)
            self.folders.setCurrentRow(1)
            self.refresh()

        self.work(lambda: receive(*credentials), done, "Checking the latest 50 messages…")

    def import_file(self):
        file, _ = QFileDialog.getOpenFileName(self, "Import Message", "", "Email (*.eml)")
        if file:
            self.open_path(file)

    def open_path(self, path):
        if path.startswith("mailto:"):
            link = urlparse(path)
            query = parse_qs(link.query)
            return self.compose(
                unquote(link.path), query.get("subject", [""])[0], query.get("body", [""])[0]
            )
        try:
            with open(path, "rb") as f:
                self.letters.put(decode(f.read(LIMIT + 1)))
            self.folders.setCurrentRow(1)
            self.refresh()
        except Exception as e:
            self.warn(e)

    def respond(self, forward):
        key, m = self.selected()
        if not m:
            return
        self.compose(
            "" if forward else parseaddr(m["sender"])[1],
            ("Fwd: " if forward else "Re: ") + m["subject"],
            "\n\n> " + m["body"].replace("\n", "\n> "),
        )

    def edit(self, *_):
        key, m = self.selected()
        if m and m["folder"] == "Drafts":
            self.compose(m["to"], m["subject"], m["body"], key)

    def trash(self):
        key, m = self.selected()
        if not m:
            return
        if m["folder"] == "Trash":
            m["folder"] = m.get("previous", "Inbox")
        else:
            m["previous"], m["folder"] = m["folder"], "Trash"
        self.letters.put(m, key)
        self.refresh()

    def compose(self, to="", subject="", body="", key=None):
        d = QDialog(self)
        d.setWindowTitle("New Message")
        d.resize(620, 410)
        layout = QFormLayout(d)
        dest = QLineEdit(to)
        title = QLineEdit(subject)
        content = QPlainTextEdit(body)
        layout.addRow("To", dest)
        layout.addRow("Subject", title)
        layout.addRow(content)
        buttons = QDialogButtonBox()
        draft = buttons.addButton("Save Draft", QDialogButtonBox.ButtonRole.AcceptRole)
        send = buttons.addButton("Send…", QDialogButtonBox.ButtonRole.ActionRole)
        buttons.addButton(QDialogButtonBox.StandardButton.Cancel)
        buttons.rejected.connect(d.reject)
        draft.clicked.connect(d.accept)
        send.clicked.connect(lambda: d.done(2))
        layout.addRow(buttons)
        choice = d.exec()
        if choice == 0:
            return
        record = dict(
            to=dest.text().strip(),
            subject=title.text(),
            body=content.toPlainText(),
            folder="Drafts",
            date=formatdate(localtime=True),
            sender=self.config.get("account", {}).get("Address", "Me"),
        )
        key = self.letters.put(record, key)
        self.folders.setCurrentRow(2)
        self.refresh()
        if choice != 2:
            return
        if not record["to"] or not self.confirm("Send this message to " + record["to"] + "?"):
            return
        creds = self.credentials()
        if not creds:
            return
        try:
            message = outgoing(creds[0], record)
        except ValueError as e:
            return self.warn(e)

        def sent(_):
            record.update(folder="Sent", sender=creds[0]["Address"])
            self.letters.put(record, key)
            self.folders.setCurrentRow(3)
            self.refresh()

        self.work(lambda: deliver(*creds, message), sent, "Sending…")
