"""Local, encrypted Borg snapshots. Each restore uses a fresh private folder."""

import json
import subprocess
import tempfile
from datetime import datetime
from common import *


class Vault:
    def __init__(self, directory, secret):
        if not directory or not Path(directory).is_dir():
            raise ValueError("Choose an existing backup destination.")
        self.parent = Path(directory).resolve(strict=True)
        self.repo = self.parent / "Glacier Backups"
        if self.repo.is_symlink() or "::" in str(self.repo):
            raise ValueError("Choose a different destination.")
        if not secret or "\n" in secret:
            raise ValueError("Enter a backup password.")
        self.secret = secret

    def run(self, *args, cwd=None):
        env = {k: v for k, v in os.environ.items() if not k.startswith("BORG_")}
        env.update(BORG_PASSPHRASE_FD="0", BORG_NON_INTERACTIVE="yes")
        result = subprocess.run(
            ["/usr/bin/borg", *map(str, args)],
            cwd=cwd,
            env=env,
            input=self.secret.encode(),
            capture_output=True,
        )
        if result.returncode:
            raise RuntimeError(
                result.stderr.decode(errors="replace")[-700:]
                or "Borg could not complete the operation."
            )
        return result.stdout

    def create(self, source):
        if not source or not Path(source).is_dir():
            raise ValueError("Choose a folder to back up.")
        source = Path(source).resolve(strict=True)
        if self.repo.is_relative_to(source) or source.is_relative_to(self.repo):
            raise ValueError("Keep the backup repository outside the source folder.")
        if not self.repo.exists():
            self.run("init", "--encryption=repokey-blake2", self.repo)
        stamp = datetime.now().strftime("Glacier-%Y-%m-%d-%H%M%S-%f")
        self.run(
            "create",
            "--compression",
            "lz4",
            f"{self.repo}::{stamp}",
            "./" + source.name,
            cwd=source.parent,
        )
        return stamp

    def list(self):
        return json.loads(self.run("list", "--json", self.repo))["archives"]

    def verify(self):
        self.run("check", "--verify-data", self.repo)

    def restore(self, name, folder):
        if not folder or not Path(folder).is_dir():
            raise ValueError("Choose a restore folder.")
        parent = Path(folder).resolve(strict=True)
        if parent.is_relative_to(self.repo):
            raise ValueError("Restore outside the repository.")
        if not name or name not in {a["name"] for a in self.list()}:
            raise ValueError("Select an available backup.")
        dest = Path(tempfile.mkdtemp(prefix="Glacier Restore ", dir=parent))
        self.run("extract", f"{self.repo}::{name}", cwd=dest)
        return dest


class Backup(Window):
    def __init__(self):
        super().__init__("Backup", 840, 515)
        self.settings = Store("backup-options")
        self.button("Back Up Now", lambda: self.start("create"), "Ctrl+B")
        self.button("Browse Backups", lambda: self.start("list"))
        self.button("Verify", lambda: self.start("verify"))
        self.button("Restore…", lambda: self.start("restore"))
        self.bar.addSeparator()
        self.button("Open Destination", self.browse)
        center = QWidget()
        v = QVBoxLayout(center)
        v.setContentsMargins(18, 16, 18, 12)
        header = QHBoxLayout()
        logo = QLabel()
        logo.setPixmap(QIcon.fromTheme("glacier-backup").pixmap(72, 72))
        header.addWidget(logo)
        header.addWidget(QLabel("<h2>Backup</h2>Keep dated copies of a folder on a separate disk."))
        header.addStretch()
        v.addLayout(header)
        form_layout = QFormLayout()
        v.addLayout(form_layout)
        self.fields = {}
        for key in ["Source", "Destination"]:
            row = QHBoxLayout()
            self.fields[key] = QLineEdit(
                self.settings.get(key, str(Path.home() / "Documents") if key == "Source" else "")
            )
            self.fields[key].setReadOnly(True)
            btn = QPushButton("Choose…")
            btn.clicked.connect(lambda _, name=key: self.choose(name))
            row.addWidget(self.fields[key])
            row.addWidget(btn)
            form_layout.addRow(key, row)
        self.items = table(["Backup", "Created", "Archive ID"])
        self.items.setColumnWidth(0, 305)
        self.items.setColumnWidth(1, 222)
        v.addWidget(self.items)
        v.addWidget(QLabel("Keep the password in a safe place. Restore always creates a new folder."))
        self.setCentralWidget(center)
        self.status.setText("Choose a destination to begin.")

    def choose(self, name):
        if self.job:
            return
        directory = QFileDialog.getExistingDirectory(self, "Choose " + name)
        if directory:
            self.settings.put(directory, name)
            self.fields[name].setText(directory)
            if name == "Destination":
                self.items.clear()

    def browse(self):
        folder = self.fields["Destination"].text()
        if folder:
            QProcess.startDetached(str(Path.home() / ".local/bin/glacier-core"), ["files", folder])

    def start(self, action):
        if self.job:
            return
        src, dest = [f.text() for f in self.fields.values()]
        if not dest or not Path(dest).is_dir():
            return self.warn("Choose an available destination folder.")
        new = action == "create" and not (Path(dest) / "Glacier Backups").exists()
        if action == "create":
            if not Path(src).is_dir():
                return self.warn("Choose an available source folder.")
            if os.stat(src).st_dev == os.stat(dest).st_dev and not self.confirm(
                "Both folders use the same disk. A disk failure can destroy both copies. Continue?"
            ):
                return
        if action == "restore":
            selected = self.items.currentItem()
            if not selected:
                return self.warn("Select a backup first.")
            archive = selected.text(0)
            folder = QFileDialog.getExistingDirectory(self, "Restore into a new folder here")
            if not folder:
                return
        prompt = "Create a password for this repository" if new else "Repository password"
        password, ok = QInputDialog.getText(self, "Backup", prompt, QLineEdit.EchoMode.Password)
        if not ok or not password:
            return
        if new:
            again, ok = QInputDialog.getText(
                self, "Backup", "Repeat the password", QLineEdit.EchoMode.Password
            )
            if not ok or password != again:
                return self.warn("The passwords do not match.")

        def task():
            vault = Vault(dest, password)
            message = "Available backups"
            if action == "create":
                message = "Created " + vault.create(src)
            elif action == "verify":
                vault.verify()
                message = "Borg verified the repository and archive data."
            elif action == "restore":
                message = "Restored to " + str(vault.restore(archive, folder))
            return message, vault.list()

        def done(result):
            message, rows = result
            self.items.clear()
            for a in reversed(rows):
                QTreeWidgetItem(self.items, [a["name"], a["time"][:19].replace("T", " "), a["id"][:16]])
            self.status.setText(message)
            if action == "restore":
                self.warn(message)

        self.work(task, done, "Working with the backup repository…")
