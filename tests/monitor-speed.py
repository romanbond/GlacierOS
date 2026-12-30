"""Measure the installed My Processes filter with a fixed synthetic table."""
import os
from pathlib import Path
import statistics
import sys
import tempfile
import time

sys.path.insert(0, str(Path.home() / ".local/lib/glacier-suite"))
with tempfile.TemporaryDirectory() as tmp:
    os.environ.update(XDG_DATA_HOME=tmp, QT_QPA_PLATFORM="offscreen")
    from utilities import QApplication, ActivityMonitor, psutil

    app = QApplication([])
    window = ActivityMonitor()
    window.timer.stop()
    user = psutil.Process().username()
    window.scope.setCurrentIndex(1)
    window.samples = [(i, "test", 0.1, 3, 4096, user if i % 4 == 0 else "root", 1) for i in range(1000)]
    window.render()
    times = []
    for _ in range(11):
        start = time.perf_counter()
        window.render()
        times.append(round((time.perf_counter() - start) * 1000, 2))
        assert window.items.topLevelItemCount() == 250
    print("My Processes 1000 rows, ms", times, "median", statistics.median(times))
