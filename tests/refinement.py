"""Check desktop policy, keyboard navigation, safe recovery and idle sampling."""
import os
import secrets
import subprocess
import sys
import tempfile
import time
from pathlib import Path
import dbus

home = Path.home()
sys.path.insert(0, str(home / ".local/lib/glacier-suite"))
sys.path.insert(0, str(Path("scripts/guest").resolve()))
from profile import configure, PROFILE


def check_power():
    bus = dbus.SessionBus()
    service = "org.kde.Solid.PowerManagement"
    obj = bus.get_object(service, "/org/kde/Solid/PowerManagement")
    assert obj.currentProfile() == "AC" and obj.isActionSupported("DPMSControl")
    name = "org.freedesktop.PowerManagement.Inhibit"
    api = dbus.Interface(bus.get_object(service, "/" + name.replace(".", "/")), name)
    initial = api.HasInhibit()
    assert not initial, "Use an idle test session without an existing sleep inhibitor"
    cookie = api.Inhibit("Glacier test", "Verify temporary idle inhibition")
    try:
        start = time.monotonic()
        while not api.HasInhibit():
            if time.monotonic() - start > 10:
                raise TimeoutError("PowerDevil did not register the inhibition")
            time.sleep(.2)
        print("PowerDevil registered the request after", round(time.monotonic() - start, 2), "s")
    finally:
        api.UnInhibit(cookie)
    time.sleep(.5)
    assert api.HasInhibit() == initial
    print("PowerDevil AC profile, display control and temporary inhibition passed. Prior inhibition:", bool(initial))


def timeout(path):
    return subprocess.check_output(["kreadconfig6", "--file", path, "--group", "AC", "--group",
                                    "Display", "--key", "TurnOffDisplayIdleTimeoutSec"], text=True).strip()


check_power()
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    test = root / "test-home"
    config = test / ".config"
    config.mkdir(parents=True)
    (test / ".local/share").mkdir(parents=True)
    os.environ.update(HOME=str(test), XDG_DATA_HOME=str(test / ".local/share"),
                      XDG_CACHE_HOME=str(test / ".cache"), XDG_CONFIG_HOME=str(config),
                      QT_QPA_PLATFORM="offscreen")
    from common import QApplication, Qt, QToolButton, Store, DATA
    from utilities import ActivityMonitor
    from backup import Vault
    from PyQt6.QtTest import QTest

    configure(test)
    file = config / "powerdevilrc"
    assert timeout(file) == "600"
    file.write_bytes(PROFILE.replace(b"=600", b"=720"))
    configure(test)
    assert timeout(file) == "720"
    vault = Vault(root, secrets.token_urlsafe(32))
    archive = vault.create(config)
    file.write_bytes(b"[AC][Display]\nTurnOffDisplayIdleTimeoutSec=broken\n")
    assert not timeout(file).isdigit()
    vault.verify()
    recovered = vault.restore(archive, root) / ".config/powerdevilrc"
    assert timeout(recovered) == "720" and timeout(file) == "broken"
    recovered.replace(file)
    assert timeout(file) == "720"
    print("Restored a custom AC profile after an invalid value. KDE read the original 720 seconds.")
    Store("test").put({"note": "sample"})
    database = DATA / "library.sqlite"
    assert database.stat().st_mode & 0o777 == 0o600
    database.chmod(0o644)
    configure(test)
    assert database.stat().st_mode & 0o777 == 0o600
    link = DATA / "bookmarks.json"
    link.symlink_to(file)
    try:
        configure(test)
    except RuntimeError:
        pass
    else:
        raise AssertionError("Followed unexpected link")
    print("Private records, migration and unexpected link checks passed")
    app = QApplication([])
    monitor = ActivityMonitor()
    monitor.show()
    QTest.qWait(80)
    buttons = [b for b in monitor.bar.findChildren(QToolButton) if b.property("segment")]
    assert len(buttons) == 3 and all(b.accessibleName() for b in buttons)
    buttons[0].setFocus()
    QTest.keyClick(buttons[0], Qt.Key.Key_Tab)
    assert buttons[1].hasFocus()
    QTest.keyClick(buttons[1], Qt.Key.Key_F, Qt.KeyboardModifier.ControlModifier)
    assert monitor.filter.hasFocus()
    QTest.keyClicks(monitor.filter, "missing-test-process")
    assert monitor.items.topLevelItemCount() == 0
    QTest.keyClick(monitor.filter, Qt.Key.Key_M, Qt.KeyboardModifier.ControlModifier)
    QTest.qWait(80)
    assert monitor.isMinimized() and not monitor.timer.isActive()
    monitor.showNormal()
    QTest.qWait(80)
    assert monitor.timer.isActive()
    print("Accessible toolbar names, Tab, Ctrl+F, filtering, Ctrl+M and timer restart passed")
