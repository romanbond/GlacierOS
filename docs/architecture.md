# Platform

[Decision 0001](decisions/0001-platform.md) defines the development VM.
Debian 13 supplies the kernel, firmware interfaces, systemd, APT, security updates and package signatures.
Use Plasma 6 for panels, notifications and session control. KWin manages windows, effects and composition.
Prefer Wayland for input isolation, per-display scaling and supported development. Use XWayland for legacy clients.
Test X11 separately if SPICE resize, clipboard, shortcuts or global menu support fail. X11 permits broader access to other clients.
Record the exact session and renderer for each test. Keep a working login path during changes.

Use Qt 6 Widgets and KDE Frameworks 6 for applications. Use C++ for native code and QML for Plasma components.
Use shell and Python for setup and measurements. Use CMake, Ninja and Qt Test for builds.
Keep the original Debian packages intact. Check upstream interfaces before creating a fork.

## Application decisions

| Task | First choice | Decision criterion |
|---|---|---|
| File management | Configure Dolphin | Extend preview integration only if keyboard navigation cannot call an external viewer |
| Preferences | Configure System Settings | Reuse settings modules. Add a Qt index only if grouping fails usability tests |
| Terminal and text | Configure Konsole and KWrite | Use profiles and shared Qt styles. Preserve standard shortcuts |
| Preview | Test Dolphin, Okular and Gwenview | Prototype a Qt viewer only for missing spacebar behavior or file types |
| Calculator | Configure KCalc | Check keyboard entry, history and compact mode |
| Browser and mail | Firefox ESR and Thunderbird or KMail | Keep vendor security updates. Measure mail background services before selection |
| Calendar and contacts | KOrganizer and KAddressBook | Check local storage and Akonadi costs |
| Music and photos | Strawberry and digiKam | Test offline libraries and indexing controls |
| Activity and disks | Plasma System Monitor and KDE Partition Manager | Keep privileged operations in maintained tools |
| Backup | BorgBackup | Test restores before adding a Qt interface |
| Search and widgets | KRunner and Plasma | Extend missing functions after checking local providers |

Reserve desktop/ for session components and themes/ for original styles. Keep application integrations under applications/.
Keep package inputs under packages/ and tests under tests/. Reserve distribution/ for Phase 8.
