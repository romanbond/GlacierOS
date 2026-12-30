# Phase 7 refinement

The test system is Glacier OS Development on Debian 13 ARM64.
The Mac holds the source and the private test evidence.
The test session uses Plasma Wayland at 1920 × 1080 and 100% scale.
KWin reports OpenGL through virgl and ANGLE on Apple M5 Max.
The [machine record](../packages/changes.json) lists the guest paths.
The [package inventory](../packages/refinement.lock.tsv) records 1,413 package versions.

## Changes and purpose

| Area | Implementation and result |
|---|---|
| Security | The SSH server rejects forwarding, root login, passwords and interactive password prompts. A new key connection worked after the change. The shared directory retains nodev, nosuid and noexec. The suite uses mode 0700 for its directory and 0600 for private records. The owner alone can read these records. |
| Power | PowerDevil and UPower manage the virtual AC display. Energy Saver opens KDE Power Management from System Preferences. The initial profile turns the screen off after ten minutes or one minute when locked. The VM stays awake for private remote development. Setup preserves existing user profiles. |
| Performance | Activity Monitor reads the current username once per filter operation. It stops sampling when minimized and resumes with a fresh rate interval. |
| Accessibility and appearance | The shared Aqua toolbars support Tab navigation and meaningful names for symbol buttons. GTK exposes names for the address and search controls. The Qt applications share Minimize and Zoom controls. System Preferences shows a keyboard focus highlight and literal ampersands. |
| Updates | The previous preview held the kernel back. The revised workflow allows new dependencies and forbids removals. Apply checks the proposed operations against the saved preview. It records package versions before and after the update. |

The project uses Debian's PowerDevil and UPower packages without copying their code.
The guest copyright records list GPL-2.0-or-later for PowerDevil and GPL-2+ for UPower.
The browser retains its in-window GTK menus. Qt applications use the global menu.

## Reproduction

1. Verify the stopped Phase 6 copy and the dedicated guest connection.
2. Run `scripts/bootstrap/refinement` on the Mac.
3. Follow the [reviewed update procedure](development-setup.md#maintenance).
4. Restart the development VM and log in to a clean test session.
5. Run `scripts/host/ssh 'cd ~/GlacierOS && scripts/test/refinement'` on the Mac.

The package check requires an exact match to the recorded versions.
Review any later Debian version changes before updating the inventory.
The [desktop test](../tests/desktop-launch.py) uses installed desktop entries and isolated application data.
A temporary [KWin script](https://develop.kde.org/docs/plasma/kwin/api/) reports new windows.
The test checks the process marker before asking KWin to close a test window.
It unloads the script on exit. Use an unlocked test session without other windows or sleep inhibitors.
The [baseline procedure](../tests/README.md) runs separately from application tests.

## Measurements

| Test | Observed result |
|---|---|
| Kernel update | Debian installed linux-image-6.12.123+deb13-arm64 and retained 6.12.122. It also updated linux-image-arm64, linux-libc-dev and sudo. The new kernel booted. A second preview showed no pending updates. |
| Startup | systemd measured 6.430 s to finish startup. The desktop panel query returned two panels 5.159 s after the automatic test session began. This includes the test connection overhead. |
| Idle sample | After a 60 s wait, the guest used 934.3 MiB excluding available RAM. The 10 s CPU sample was 0.82%. SSH activity overlapped the end of this sample. |
| Dolphin | Three D-Bus window registrations took 1,091, 813 and 983 ms. The median was 983 ms. |
| Overview | Five activations took 457, 331, 371, 338 and 248 ms. Five releases took 578, 436, 384, 573 and 425 ms. These measure changes in effect state. KWin did not supply frame times. |
| My Processes | The median fell from 70.00 to 7.01 ms on the same guest before reboot. Each run used eleven timed filters on 1,000 synthetic rows. Each filter returned 250 rows. This measurement excludes process collection and screen painting. |

The test login reset the automatic login setting to an empty user with Relogin=false.
The system and user checks found no failed services.
Repeat installation retained the package inventory and the existing profile.

## Recovery rehearsal

The [profile test](../tests/refinement.py) saved a temporary profile with a 720 second timeout.
It wrote an invalid timeout to the test file. Borg verified the encrypted archive.
KDE read the original value from the restored copy. The damaged file remained unchanged until the test replaced it.
The test verified the value again after replacement. The guest's own configuration never changed.
The application tests verified two encrypted document archives and restored the earlier version to a separate folder.
The newer source file remained intact.

## Failures and corrections

| Observation | Resolution |
|---|---|
| The old update command omitted the new kernel dependency. | The revised plan included one new package and three upgrades with zero removals. |
| KDE could not contact UPower after the minimal PowerDevil install. | Added UPower explicitly. Its service and PowerDevil both started. The VM reports no physical battery. |
| A one-second power inhibition test failed. | A separate poll showed activation after about five seconds. The revised test waits for the state change and verifies release. |
| The first KWin test selected the wrong D-Bus method signature. | The test supplies the two string arguments explicitly. |

## Limitations and untested work

The VM reports no battery charge thresholds. No test attempted physical sleep, wake, battery drain or hibernation.
The power test verified temporary prevention of sleep. It did not time a physical display shutdown.
WebKit used software rendering. Qt reported no NVIDIA video backend. A WebKit subprocess reported a D-Bus warning at exit.
The toolkit also logged layout and thread cleanup warnings. The window checks do not establish audible playback or screen reader output.
No live mail account, public browser session, personal files or external disk participated.
The tests did not measure dropped frames, host clipboard transfer or a full VM restore.
The recovery copies share the Mac's storage. Only the development VM ran.
No distribution work started.

## Checkpoint and second run

UTM created the stopped Glacier OS phase7 copy at b219360.
The Mac stores its separate identifier in .local/evidence/phase7.clone.
The Phase 6 copy stayed stopped. Only Glacier OS Development restarted.
The guest booted in 6.637 seconds. The panel query succeeded after 5.642 seconds.
SSH, the login screen, the test session and the normal login configuration passed verification.
The second full run passed all 15 desktop launches, profile recovery and the application tests.
The clean idle period measured 0.09% CPU over ten seconds and 873.0 MiB of RAM.
The filter median was 7.17 ms. PowerDevil registered the test request after 5.18 seconds.
The dock opened System Preferences. Entering energy in the search field left only Energy Saver enabled.

**Open performance issue.** Dolphin registered in 985 ms at the median after the restart.
The [Phase 2 baseline](phase-2-review.md) was 253 ms.
The five Overview activations took 305–376 ms. Phase 2 took 64–144 ms.
A repeat with QT_STYLE_OVERRIDE=Fusion gave a Dolphin median of 884 ms.
QT_STYLE_OVERRIDE=GlacierAqua gave 1,046 ms. Both used three trials in the same session.
The difference between styles accounts for only part of the observed delay.
The measurements include D-Bus polling overhead. They do not isolate the cause.
The post-restart evidence files are phase7-clean-idle.log, phase7-restart.log, phase7-control.log and phase7-search.png.
Phase 7 stops here for review.

## Manual check (one minute)

1. Open System Preferences from the dock.
2. Click the search field.
3. Enter `Energy Saver`.
4. Press Return.
5. Confirm that Power Management shows a ten-minute screen timeout and a one-minute locked timeout.

## Desktop compatibility

All 15 desktop entries opened a window with the expected application identifier.
The test passed a local folder, text file, PNG and HTML file to the corresponding entries.
The median time to KWin window registration was 435 ms. Times include launcher and test observer overhead.

| Desktop entry | ms | Desktop entry | ms | Desktop entry | ms |
|---|---:|---|---:|---|---:|
| System Preferences | 540 | Files | 449 | Text Editor | 483 |
| Preview | 396 | Calculator | 416 | Terminal | 605 |
| Calendar | 491 | Contacts | 407 | Mail | 402 |
| Music | 453 | Photos | 355 | Activity Monitor | 435 |
| Disk Utility | 424 | Backup | 419 | Browser | 582 |

I clicked System Preferences in the dock and opened Energy Saver and Accessibility.
Power Management displayed the ten-minute and one-minute settings.
The first complete run of the temporary inhibition test took 5.48 seconds to activate. The test confirmed release.
The Aqua gallery produced 13 captures at each of 100%, 150% and 200% application scale.
All three CTest groups and the earlier application suite passed.
The tests used local browser pages, simulated mail servers and synthetic media.

The Mac stores evidence under .local/evidence/. The files stay outside Git.
The timing records are phase7-speed.log, phase7-idle.log, phase7-effects.log and phase7-tests.log.
The update records include phase7-plan.log, phase7-apply.log and phase7-repeat.log.
The captures are phase7-preferences.png, phase7-energy.png, phase7-access.png, phase7-monitor.png and phase7-backup.png.

## Source inventory

Paths start at the GlacierOS repository root.

    CHANGELOG.md
    README.md
    applications/core/preferences.cpp
    applications/core/window.h
    applications/extended/browser.py
    applications/extended/common.py
    applications/extended/utilities.py
    docs/development-setup.md
    docs/phase-7-review.md
    docs/roadmap.md
    packages/changes.json
    packages/refinement.list
    packages/refinement.lock.tsv
    scripts/bootstrap/refinement
    scripts/guest/packages
    scripts/guest/profile.py
    scripts/guest/refinement
    scripts/guest/refinement-system
    scripts/guest/update
    scripts/recovery/checkpoint
    scripts/test/refinement
    scripts/test/repository
    tests/README.md
    tests/browser.py
    tests/desktop-launch.py
    tests/monitor-speed.py
    tests/refinement.py
