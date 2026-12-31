# Local changes

## Phase 0

Inspected host resources, UTM 4.7.5 automation and Git. Recorded the architecture, design plan, upstream review,
acceptance tests and recovery procedure. Verified Debian's compressed ARM64 archive with SHA-512.
The phase commit records the exact file inventory. No guest or desktop result belongs to this phase.

## Phase 1

Created Glacier OS Development in UTM. Verified Debian 13.8 ARM64, 8 CPUs, 16 GiB allocation,
128 GiB disk, active VirtIO display, HDA output device and SPICE port. Checked the guest key before SSH access.
Confirmed the Mac-only listener. Disabled root SSH and verified the password requirement for sudo.
Repeated the Qt and Frameworks test after reboot. Tested the VirtFS outbox after the first write failed at the share root.
Recorded 643 package versions. Created the stopped Glacier OS phase1 clone and checked its separate identifier.
The desktop session still needs sound, resize and clipboard checks. No restore rehearsal yet.

## Phase 2

Installed Plasma 6.3.6 and KWin Wayland. Recorded 1,245 Debian package versions.
Added the global menu and a centered task panel. Corrected the panel order and a two-minute network wait.
Disabled automatic login after testing. Verified repeat setup, acceleration, scaling, application menus and minimization.
Saved original captures outside Git. Created and inspected the stopped Glacier OS phase2 copy.
See [baseline results and open checks](docs/phase-2-review.md). Stop here for review.

## Phase 3

Added the native Glacier Aqua and Graphite styles, silver KWin frame, Plasma panel skin, GTK 3 settings,
original application icons and generated wallpaper. Added the five-page gallery and automated scale captures.
Fixed the guest session menu prefix and GTK settings after initial integration checks.
Verified the guest password change, key-only SSH, restart, gallery and Phase 3 stopped copy.
See the [Phase 3 review](docs/phase-3-review.md) for results and limits.

## Phase 4

Added a glass dock, a global application title and a search control to Plasma.
Connected KWin window selection, four Spaces and desktop shortcuts to a Qt overlay service.
Implemented local search, the Downloads stack, Dashboard and a separate Quick Look process.
The Glacier Qt style connects the Dolphin file selection to Space.
The [review](docs/phase-4-review.md) records interaction tests, supported formats and limits.

## Phase 5

Added Files, System Preferences, Text Editor, Calculator and Preview to the shared Qt application build.
Integrated a Konsole profile and a Terminal launcher. Registered the six applications in Plasma and the dock.
Connected folder results and Downloads to Files. Added scientific notation to the shared arithmetic parser.
The [review](docs/phase-5-review.md) records supported formats, session tests and limitations.

## Phase 6

Installed Browser, Mail, Calendar, Contacts, Music, Photos, Activity Monitor, Disk Utility and Backup.
Added nine original icons and file associations. Preserved custom dock layouts.
Verified isolated local records, browser navigation, media playback, volume inspection and a Borg restore.
The [review](docs/phase-6-review.md) describes the limits of the tests.

## Phase 7

Added Energy Saver, keyboard access, private record permissions and SSH forwarding restrictions.
Reduced filter work and stopped Activity Monitor sampling while minimized.
Verified the Debian kernel update, desktop launchers and recovery of damaged synthetic settings.
See the [measurements and test limits](docs/phase-7-review.md).

## Classic menu and browser refinement

Added a system menu, private artwork installation and global browser controls.
The browser uses a Safari 4 layout and session previews. See the [test record](docs/classic.md).

## Terminal and Dock refinement

Added the 80 × 24 Terminal window, eight profiles, movable tabs and the global Terminal menu.
Matched the 13 default application positions, three stacks and Trash to the supplied desktop image.
Removed the dark bars under the icons. See the [tests and file inventory](docs/terminal.md).

## Finder and desktop refinement

Reworked the file manager views, sidebar, toolbar, status bar and Cover Flow.
Added the Finder menus on the desktop, translucent panel, three Dock stacks and desktop shortcuts.
See the [comparison and test record](docs/finder.md).
