# Finder and desktop

Glacier OS Development uses the existing Debian file manager with a new Finder interface.
The 26 local references in `OSXSnowLeopardScreenshots/` guided this revision.
Git excludes the references, original icon pack, wallpaper and guest screenshots.

## Comparison

| Reference | Glacier implementation |
| --- | --- |
| Finder Home | 897 × 648 client area, 135-pixel sidebar, 31-pixel toolbar and 23-pixel status bar |
| Applications and Utilities | Private artwork, actual application launchers and a Utilities folder |
| Finder Cover Flow | Black preview area, tilted neighboring covers, mirrored images, slider and sortable file list |
| Desktop and Finder Go menu | 22-pixel translucent top panel, Finder menus, account menu and two desktop shortcuts |
| Stacks | Dark panel with a pointer, icon grid and Open in Finder |

The toolbar has two navigation buttons, four view buttons, an action menu and a search field.
The sidebar shows local devices, shared locations, places and searches.
The Shared Folder banner appears inside the mounted Glacier share.
The home folder shows the guest's actual files. No mock folders or network devices appear.
The status bar shows the selection, available disk space and an icon size control.
The file list sorts numbers in names in numeric order.

The idle desktop shows Finder, File, Edit, View, Go, Window and Help.
Active applications retain their own menus. The account menu opens the home folder, System Preferences or the screen lock.
The Dock has a thinner edge, reflections, soft shadows and running lights.
Click a stack to see its contents. Right-click Applications for the full KDE launcher.
The installer adds Glacier HD and Time Machine only on an empty guest desktop.
Glacier HD opens the filesystem root. Time Machine opens the existing backup utility.

## Manual check

Allow two minutes.

1. Open Finder from the Dock.
2. Click Applications in the sidebar.
3. Enter `Mail` in the search field.
4. Click the fourth view button.
5. Confirm that Cover Flow shows Mail above the selected row.

## Scope

The application grid lists selected installed launchers. It does not install Apple software.
The system uses Debian applications, fonts, window decorations and keyboard shortcuts.
The menu bar keeps live Plasma controls. Network and Trash use Dolphin.
Search For scans visible files in the guest home folder without following symbolic links.
The folder search field filters names in the current view.
Image previews use bounded thumbnail sizes. Large files and unsupported formats use icons.
Documents and Downloads show up to 60 entries per stack. Open in Finder shows the full folder.
The development VM has no separate Time Machine volume.

## Installation

Run `scripts/bootstrap/finder` from the Mac project root after the Terminal refinement.
The installer uses the existing packages. It transfers only the selected private icons to the pinned VM.
The installer saves the previous binaries, launcher, panel configuration and theme under
`/home/glacier/.local/state/glacier/before-finder/`.
The two guest desktop files are `/home/glacier/Desktop/GlacierHD.desktop` and `/home/glacier/Desktop/TimeMachine.desktop`.
The source installation paths are in [the guest installer](../scripts/guest/finder).
The existing Phase 7 recovery copy remains separate. Phase 8 remains on hold.

## Verification

All four CTest groups passed. The Finder test created 12 synthetic images.
It verified numeric sorting, view changes, arrow navigation, the Cover Flow slider, filtering and navigation history.
It also checked the Utilities folder, the icon size slider and protection against changes to application entries.
The existing file test passed for rename, copy, paste and Back.

The full desktop test suite passed. KWin detected all 16 application windows.
The file manager reached KWin in 643 ms. The test resolved all 13 Dock launchers.
The development guest retained its active Wayland session and SSH connection.
The desktop test also checked power management, private records, keyboard access and sample settings recovery.
The local regression log is `.local/evidence/finder-regression.log`.

I opened Home from the desktop Go menu. I opened the Applications stack from the Dock.
I checked the live menu, Dock, icon grid, date and Cover Flow against the supplied screenshots.
The Cover Flow sample used local links to the installed wallpapers in the ignored guest build directory.
The first rendering let adjacent covers show through each other. Opaque backing now separates the previews.
The guest locked during screenshot capture. I repeated the captures without changing automatic locking.
The VM still reports software rendering for WebKit and no NVIDIA video acceleration.
I did not restart the VM or test on physical hardware.

## Changed files

Paths start at `/Users/romanbond/GitHub/GlacierOS/`.

    .gitignore
    CHANGELOG.md
    CMakeLists.txt
    README.md
    applications/core/files.cpp
    applications/core/finderart.h
    applications/core/icons/glacier-hd.svg
    applications/core/main.cpp
    desktop/catalog.h
    desktop/dock/contents/ui/Tile.qml
    desktop/dock/contents/ui/main.qml
    desktop/menu-bar/contents/ui/main.qml
    desktop/shell.cpp
    desktop/spotlight/contents/ui/main.qml
    desktop/spotlight/search.cpp
    desktop/widgets.h
    docs/finder.md
    scripts/bootstrap/finder
    scripts/guest/core.py
    scripts/guest/finder
    scripts/guest/finder-shortcuts.py
    scripts/guest/layout.py
    scripts/guest/menu-icons.py
    scripts/host/classic-icons
    tests/core.cpp
    themes/plasma/panel-background.svg
