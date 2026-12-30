# Phase 5 core applications

The six applications run in the Debian ARM64 development VM.
The [Snow Leopard guide](https://512pixels.net/downloads/OS-X-docs/10-6/Welcome%20to%20Snow%20Leopard.pdf#page=7)
and its [Cover Flow example](https://512pixels.net/downloads/OS-X-docs/10-6/Welcome%20to%20Snow%20Leopard.pdf#page=14)
guided the toolbar, sidebar, document previews and compact window layout.
The applications use the Glacier Aqua Qt style, original artwork and installed KDE icons.

## Applications

| Application | Implementation and controls |
|---|---|
| [Files](../applications/core/files.cpp) | Ctrl+1 through Ctrl+4 select icons, list, columns and Cover Flow. Use the arrow keys or mouse wheel in Cover Flow. Space opens Quick Look. Ctrl+L opens a path. F4 starts Terminal in the current folder. |
| [System Preferences](../applications/core/preferences.cpp) | The grouped index filters settings as you type. Enter opens the first match. The Dock pane controls magnification, bounce and automatic hiding. Other panes open KDE System Settings. |
| [Terminal](../applications/core/glacier-terminal) | Konsole uses the Glacier profile with a white background, an 80-column starting width and 10,000 history lines. Ctrl+Shift+T opens a tab. |
| [Text Editor](../applications/core/editor.cpp) | Edit UTF-8 plain text or simple formatted HTML. Use Ctrl+F to find and replace. Use the File menu to save, export a PDF or print. |
| [Calculator](../applications/core/calculator.cpp) | Enter expressions with parentheses and arithmetic operators. Ctrl+T toggles the paper tape. Ctrl+2 toggles scientific functions in radians. |
| [Preview](../applications/core/viewer.cpp) | Open a PDF or image. Use thumbnails and text search for PDFs. Zoom, rotate and export images. Ctrl+P opens the print dialog. |

## Design and limits

The [shared window](../applications/core/window.h) supplies common menu commands and compact toolbar buttons.
Five modes of glacier-core each have a separate desktop identity. Each window runs in a separate process.
The Terminal launcher uses Konsole to retain shell handling, job control and keyboard support.
The launcher hides only its own toolbars through the Konsole session interface.
The application name in the global menu is Terminal. Konsole still supplies the window title and menus.

Files uses a Qt file model for local folders and KDE KIO for transfers and Trash.
Its search field filters names in the current folder. Use desktop Search for a wider search.
Dolphin handles network locations, the application browser and Trash browsing.
The Downloads stack and desktop Search open local folders in Files.
Glacier registers local folders, plain text, PDF, PNG, JPEG, BMP and GIF types when no explicit user default exists.

Text Editor limits input to UTF-8 files up to 16 MiB. Save formatted text as HTML.
Editing an existing HTML page can change its markup. The editor does not preserve arbitrary web page structure.
Preview reads single image frames up to 60 megapixels. Export creates a PNG or JPEG.
PDF editing, locked PDFs, physical printing and full color management remain outside the verified workflows.
The system needs drivers and hardware for the corresponding settings panes.

## Installation and recovery

Start with the running Phase 4 Plasma session. Run `scripts/bootstrap/core` from the repository root on the Mac.
The bootstrap verifies the Phase 4 copy record and transfers the local Git revision to the dedicated guest.
It builds the programs, installs the user files, refreshes Plasma and runs the suite.
The [guest installer](../scripts/guest/core.py) retains custom dock layouts and replaces the original Phase 4 pin list.
The installer saves the previous panel file under ~/.local/state/glacier/before-core/.
See [the guest file inventory](../packages/changes.json) for exact paths. Phase 5 needs no additional installed packages.
Use the stopped Glacier OS phase4 copy and the [recovery procedure](security.md) for full rollback.

## Verification

The [test script](../scripts/test/core) checks the previous interaction suite, all six launchers, icons, the Konsole profile and a terminal command.
The [Qt tests](../tests/core.cpp) create temporary documents and use a private offscreen clipboard.
They cover filtering, view switching, renaming, copying, pasting, history, a text save with CRLF line endings, formatting,
arithmetic, the paper tape, PDF page navigation, image rotation and preference filtering.
The tests passed in the ARM64 VM. Repeated setup retained one dock and the six launchers.
The guest reported Files, Text Editor and Preview as the registered defaults for the tested file types.
The live UTM test selected the project roadmap in Files, switched to Cover Flow and opened Quick Look with Space.

The first toolbar buttons clipped their labels when actions changed state. Explicit action icon text fixed the labels.
The first Terminal launcher duplicated Konsole in the dock. Reusing the Konsole desktop identifier fixed this.
A short terminal command could exit before the window registered. The launcher skips toolbar changes for command mode.
Konsole logged a layout warning. The profile, both toolbar checks and the terminal working directory test passed.
The existing DrKonqi crash collection service reported a timeout before Phase 5 began.
The test reports do not establish hardware printing, all setting changes, every file conflict or recovery from a damaged disk.

Local captures stay outside Git under .local/evidence/. The files include flow5.png, look5.png, preferences-final.png,
terminal-final.png, editor5.png, viewer-final.png and calculator-final.png. The core directory contains four test captures.

## Manual review (about 2 minutes)

1. Open Files from the dock.
2. Click Documents.
3. Press F4 to open Terminal.
4. Enter `pwd` in Terminal.
5. Confirm that the output is `/home/glacier/Documents`.

## Restart and recovery

The full installer passed at local commit 39b9b92. The installed package list matched the Phase 4 inventory.
UTM created a separate stopped copy named Glacier OS phase5 at that revision.
No restore test ran. The development VM restarted at the login screen.
The initial SSH connection timed out during startup. The next connection succeeded.
The guest reported 6.129 seconds for kernel and user space startup.
The login test restored the normal login configuration and left automatic login off.
The three CTest suites, six Quick Look cases and Terminal command check passed after restart.
Konsole logged layout and thread cleanup warnings. The system and user service lists showed no failed units after login.
The Files dock icon opened the home directory. F4 opened a Bash session in /home/glacier/Documents after selecting Documents.
The Mac holds the post-login screenshot at .local/evidence/phase5.png.

## Source inventory

These paths start at the GlacierOS repository root.

```text
CHANGELOG.md
CMakeLists.txt
README.md
applications/core/Glacier.colorscheme
applications/core/Glacier.profile
applications/core/calculator.cpp
applications/core/editor.cpp
applications/core/files.cpp
applications/core/glacier-terminal
applications/core/icons/glacier-calculator.svg
applications/core/icons/glacier-editor.svg
applications/core/icons/glacier-viewer.svg
applications/core/main.cpp
applications/core/preferences.cpp
applications/core/viewer.cpp
applications/core/window.h
desktop/math.h
desktop/shell.cpp
desktop/spotlight/search.cpp
docs/phase-5-review.md
docs/roadmap.md
packages/changes.json
scripts/bootstrap/core
scripts/guest/core
scripts/guest/core.py
scripts/recovery/checkpoint
scripts/test/core
tests/core.cpp
tests/interaction.cpp
```
