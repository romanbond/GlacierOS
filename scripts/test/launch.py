"""Measure Dolphin window availability and KWin Overview activation in an empty test session."""
import statistics
import subprocess
import time


def query(*args):
    return subprocess.check_output(["qdbus6", *args], text=True).strip()


def dolphin():
    return next((s for s in query().split() if s.startswith("org.kde.dolphin-")), None)


def wait_for(predicate):
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if predicate():
            return
        time.sleep(0.01)
    raise TimeoutError("D-Bus condition")


if dolphin():
    raise SystemExit("Close existing Dolphin sessions first")
samples = []
for _ in range(3):
    start = time.monotonic()
    process = subprocess.Popen(["dolphin", "--new-window"], stdout=subprocess.DEVNULL)
    wait_for(dolphin)
    service = dolphin()
    window = "/dolphin/Dolphin_1"
    wait_for(lambda: window in query(service))
    samples.append(round((time.monotonic() - start) * 1000))
    time.sleep(0.5)
    query(service, window, "org.kde.dolphin.MainWindow.quit")
    process.wait(timeout=5)
print("Dolphin D-Bus window registration ms", samples, "median", statistics.median(samples))


def overview():
    return "overview" in query("org.kde.KWin", "/Effects", "org.kde.kwin.Effects.activeEffects").split()


if overview():
    raise SystemExit("Exit Overview first")
samples = []
for index in range(10):
    start = time.monotonic()
    query("org.kde.kglobalaccel", "/component/kwin", "org.kde.kglobalaccel.Component.invokeShortcut", "Overview")
    wait_for(lambda: overview() == (index % 2 == 0))
    samples.append(round((time.monotonic() - start) * 1000))
    time.sleep(0.55)
print("Overview activation ms", samples[::2], "release ms", samples[1::2])
