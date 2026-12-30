# Phase 4 desktop interaction

The primary reference is Mac OS X 10.6 Snow Leopard.
The [Snow Leopard guide](https://cdsassets.apple.com/live/6GJYWVAV/user/ma1170_welcome_to_snow_leopard.pdf#page=11)
and the [desktop management chapter](https://store.apple.com/Catalog/US/Images/TW176_SampleChap.pdf) inform the dock and window controls.
Glacier uses original graphics and native KDE windows.

## Controls

| Control | Action |
|---|---|
| Dock | Click an icon to launch, minimize or restore a window. Right-click an application to pin it or change magnification and bounce. |
| Dock files | Drop a file on an application. Drop a desktop launcher on an application tile to pin it. |
| Downloads | Click the stack for the newest 60 entries. Right-click it to open Dolphin. |
| Trash | Click the bin to open the Trash folder in Dolphin. |
| Global bar | Click the left button for applications and session commands. The active application supplies its menus when it supports menu export. |
| Meta+Space | Open local search. Meta is the guest system key. Use the arrows to select a result. Press Enter to open it. |
| Ctrl+Space in Search | Preview the selected file. Space also works when the result list has focus. |
| Space in Dolphin | Preview one selected local item. Press Space or Escape to close Quick Look. |
| F8 | Show four Spaces. Drag a window between Spaces or click a Space. |
| F9 | Show all windows in Exposé. |
| F10 | Show windows of the active application on this Space. |
| F11 | Show the desktop. |
| F12 | Toggle Dashboard. Drag a widget by its edge. Click Done to return. |
| Alt+Tab | Switch applications with the KDE task switcher. |

The host can intercept function keys. Assign other keys in System Settings under Shortcuts, Glacier.
Use Screen Edges in System Settings for hot corners. Use the bottom panel's Edit Mode for automatic hiding.
The defaults keep the dock visible and preserve the existing screen edges.

## Architecture

The [dock](../desktop/dock/contents/ui/main.qml) uses the KDE [task model](https://github.com/KDE/plasma-workspace/blob/master/libtaskmanager/tasksmodel.h).
It publishes icon positions for KWin's Magic Lamp animation. PipeWire supplies thumbnails when the compositor provides frames.
The fallback shows the application icon and window title.
The [application name](../desktop/menu-bar/contents/ui/main.qml) follows the active window.
The top panel retains the system menu, exported menus, desktop pager, system tray, clock and calendar.

The [shell](../desktop/shell.cpp) registers shortcuts and opens a temporary Wayland layer on the primary display.
KWin handles real window selection and virtual desktops.
The [search panel](../desktop/spotlight/search.cpp) ranks exact names, prefixes and substrings.
It reads installed applications, settings and up to 30,000 visible home entries without following symbolic links.
It sends no queries over the network. File results open in Quick Look. Folder results open in Dolphin.
The calculator uses a bounded arithmetic parser shared with Dashboard.

The [Dolphin integration](../desktop/quicklook/dolphin.cpp) listens for the [DolphinView selection signal](https://github.com/KDE/dolphin/blob/v25.04.3/src/views/dolphinview.h).
It needs the Glacier Qt style. It ignores text fields and leaves the clipboard unchanged.
Check the signal after a Dolphin upgrade. The context menu also offers Quick Look.
A separate [preview process](../desktop/quicklook/preview.cpp) reads local images, PDF files, plain text and metadata.
Text previews read up to 512 KiB. Document and image previews have a 128 MiB file limit.
Office previews extract text from DOCX, ODT, ODS and ODP files or shared strings from XLSX files.
They omit page layout, formulas and embedded objects. Qt Multimedia requires the matching codecs for playback.

[Dashboard](../desktop/dashboard/dashboard.cpp) saves positions and up to eight plain-text notes in ~/.config/Glacier/Dashboard.conf.
The calendar follows the local date. The clock uses local time.
Additional local widgets use up to six JSON files in ~/.local/share/glacier/widgets/.
Each file must contain a title and a value. Each file can contain up to 8192 bytes.
For example, a local source can write `{"type":"weather","title":"Station","value":"8 °C, cloudy"}` to weather.json.
Dashboard reads the files when it opens and displays the file modification time.
Weather requires a local data source. Glacier installs no feed and executes no widget scripts.

## Installation and recovery

The [bootstrap script](../scripts/bootstrap/interaction) targets the two-panel Phase 3 development VM with a running Wayland session.
Run `scripts/bootstrap/interaction` on the Mac after a local commit. The script verifies the Phase 3 copy record.
It installs seven requested Debian packages and records the [package versions](../packages/interaction.lock.tsv).
The [change inventory](../packages/changes.json) lists guest paths. The Git commit lists the source files.
The [layout installer](../scripts/guest/layout) saves the previous configuration under ~/.local/state/glacier/before-interaction/.
It stops only Plasma Shell during panel migration. Restart Dolphin to load the new style integration.
For full rollback, use the stopped Glacier OS phase3 copy with the [recovery procedure](security.md).

## Manual check (2 minutes)

1. Open Dolphin from the dock.
2. Click a local image.
3. Press Space to confirm that Quick Look shows the image.
4. Close the preview with Escape.
5. Enter `(7+5)*3` in the top-right Search field and confirm that the result is 36.

## Verification

Run `scripts/test/interaction` in the guest. It checks Qt controls, arithmetic, active services, panel contents, KWin effects and desktop count.
It also checks the current Plasma log for Glacier applet errors.
Generated samples cover PDF, DOCX text, plain text, an image, binary metadata and the audio interface.
These checks do not establish audio output or video playback.
The live test used the UTM input interface to click Search and Dashboard and to preview the Glacier wallpaper with Space.
KWin reported windowview for Exposé and overview for the two-by-two grid.
Repeated panel installation retained one dock and one global bar.
Local captures in .local/evidence include Spaces.png, Expose.png, dashboard-click.png, search4.png and preview-final.png.
The tests cover one 1920 × 1080 virtual display. Multi-monitor use and physical keyboard mappings still need hardware checks.

The first thumbnail closed when the user clicked the dock. The Plasma tooltip now reopens after minimization.
The live test captured the Quick Look thumbnail in hover6.png.
UTM sent F8 and F9 to the guest. Both activated the expected KWin effects.
Meta+Space opened the search field. The expression `7*6` returned 42 in keys4.png.

## Recovery and restart

UTM verified the stopped **Glacier OS phase4** copy of the development VM at e5fee36.
The development VM started at the normal login screen. The first SSH attempt timed out during startup.
The next connection succeeded. The guest reported 5.963 seconds for kernel and user space startup.
The one-time Wayland login test completed with automatic login off afterwards.
The system and the user session reported no failed services.
The interaction suite passed again after login. The dock opened Dolphin and the global bar displayed its menus.
The Mac holds the final captures in .local/evidence/phase4.png and .local/evidence/phase4-dolphin.png.
The stopped copy has not undergone a restore test.

## Source inventory

The following paths start at the GlacierOS repository root.

```text
CHANGELOG.md
CMakeLists.txt
README.md
desktop/dashboard/dashboard.cpp
desktop/dock/contents/config/main.xml
desktop/dock/contents/ui/Tile.qml
desktop/dock/contents/ui/dashboard.svg
desktop/dock/contents/ui/main.qml
desktop/dock/contents/ui/stack.svg
desktop/dock/contents/ui/trash.svg
desktop/dock/metadata.json
desktop/glacier-shell.service
desktop/math.h
desktop/menu-bar/contents/ui/main.qml
desktop/menu-bar/metadata.json
desktop/quicklook/dolphin.cpp
desktop/quicklook/glacier-preview.desktop
desktop/quicklook/preview.cpp
desktop/shell.cpp
desktop/spotlight/contents/ui/main.qml
desktop/spotlight/metadata.json
desktop/spotlight/search.cpp
desktop/widgets.h
docs/phase-4-review.md
docs/roadmap.md
packages/changes.json
packages/interaction.list
packages/interaction.lock.tsv
scripts/bootstrap/aqua
scripts/bootstrap/interaction
scripts/build/aqua
scripts/guest/interaction
scripts/guest/layout
scripts/guest/layout.py
scripts/guest/packages
scripts/guest/spaces
scripts/recovery/checkpoint
scripts/test/interaction
scripts/test/repository
tests/interaction.cpp
tests/preview.py
themes/qt/plugin.cpp
```
