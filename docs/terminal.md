# Terminal and Dock

This update applies to Glacier OS Development after the [classic desktop](classic.md) refinement.
The Phase 7 recovery VM remains separate and stopped. Phase 8 remains on hold.

## Terminal

The Apple menu opens Terminal. The Dock shows Terminal while it runs.
The window starts with 80 columns and 24 rows when the available screen area permits that size.
Basic uses black text on white, a block cursor, a blue scroll bar and an 11-pixel fixed-width font.
The [Snow Leopard review](https://arstechnica.com/gadgets/2009/08/mac-os-x-10-6/) identifies Menlo as the original font.
The VM lacks Menlo. Terminal selects DejaVu Sans Mono when it cannot find Menlo.
The colors and sizes approximate the reference. The Debian shell and the guest keyboard shortcuts remain available.

Terminal → Preferences opens the eight profiles. The five panels control text, window settings, shell options, keyboard options and scrollback.
Scrollback is the text that the terminal retains above the visible rows.
OK applies the selected profile to the active tab. Default sets the startup profile for new windows and tabs.
The plus and minus buttons in Preferences copy and remove custom profiles.
Advanced → Restore Original Settings resets the selected built-in profile.
The settings file is `~/.config/Glacier/Terminal.conf`. Bash reads the normal user startup file before it sets the classic prompt.
The installer leaves `~/.bashrc` intact.

| Action | Control |
| --- | --- |
| Open a tab | Ctrl+Shift+T or the plus button on the tab bar |
| Close a tab | Ctrl+Shift+W or the left close button |
| Change tabs | Ctrl+Page Up or Ctrl+Page Down |
| Open Preferences | Ctrl+, |
| Copy or paste | Ctrl+Shift+C or Ctrl+Shift+V |

QTermWidget runs an independent shell for each tab. The tab bar hides when only one tab remains.
The Terminal menu uses the desktop session bus for About, Preferences and Minimize.
The menu does not accept shell input. Konsole still handles command launches with `-e` and other special command options.

## Dock

The Dock uses the supplied desktop image for the order and spacing.
The new glass shelf retains the reflections and the running lights. The dark bars are gone.
The importer reads 16 private PNG files from the local Lion pack. Git excludes the pack and the desktop captures.
The chat bubble, address book, calendar and RTF document use new vector drawings.
The calendar shows the guest date. The Applications stack uses the address book cover from the reference.
The stacks open the application launcher, Documents and the existing Downloads stack.

| Reference positions | Guest applications |
| --- | --- |
| Finder, App Store, Dashboard | Files, Discover, Dashboard |
| Mail, Safari, iChat | Mail, Browser, Kaidan |
| Address Book, iCal, Preview | Contacts, Calendar, Preview |
| iTunes, Photo Booth | Music, Photo Booth |
| Time Machine, System Preferences | Backup, System Preferences |

The application launcher retains the other tools. The new layout replaces the pins once.
Later installations preserve changes to the pins. Photo Booth requires a click before it starts a camera.
It saves photos in Pictures. The VM has no camera.

## Deployment and recovery

The Mac command `scripts/bootstrap/terminal` applies this revision to the private development guest after the classic desktop installation.
The Debian package list adds QTermWidget, the UTF-8 development library, Discover and Kaidan.
The inventory contains 1,451 package records. Debian added 35 packages without a removal or upgrade.
The installed Debian copyright files record the licenses for QTermWidget, Discover, Kaidan and utf8proc.
The guest keeps the previous launcher, Dock, menu and panel configuration in `~/.local/state/glacier/before-terminal/`.
The [guest file record](../packages/changes.json) lists the installation paths.

## Manual check

Allow one minute.

1. Open Terminal from the Apple menu.
2. Enter `stty size`.
3. Confirm that the shell prints `24 80`.
4. Press Ctrl+Shift+T.
5. Click Terminal → Preferences to check the eight profiles.

## Verification

All four CTest targets passed. The terminal test used a temporary home directory.
It ran `stty size`, checked the white and Pro backgrounds, and loaded the saved default profile.
It also checked independent shell processes, tab shortcuts, the plus button, tab closure and the return to 24 rows.
The desktop session reported `24 80` for each of three tabs and again for the remaining tab.
The Terminal menu opened Preferences. The Dock opened Dashboard from position three.
The Dock check resolved all 13 desktop entries in the requested order.
The active Wayland session and SSH remained available.

The full refinement script passed. KWin detected all 15 existing desktop entries and the Photo Booth entry.
KWin detected the Terminal window after 322 ms and Photo Booth after 373 ms.
The existing Konsole command test also passed with a temporary working directory.
The local log is `.local/evidence/terminal-regression.log`.
The local captures are `.local/evidence/dock-check.png`, `.local/evidence/terminal-tabs-final.png`
and `.local/evidence/terminal-settings-final.png`.

### Errors and limits

The first build lacked the utf8proc development files. The package list now includes them.
The compiler also required the template keyword in the settings reader. The next build passed.
The guest reported missing NVIDIA acceleration and WebKit used software rendering.
The camera test covered startup without a camera. No test captured a photo or used a personal account.
The tests checked the Discover and Kaidan launchers without a store transaction or a chat session.
The guest did not restart during this update. The original Phase 7 copy predates these changes.

## Changed files

Paths start at `/Users/romanbond/GitHub/GlacierOS/`.

    CHANGELOG.md
    CMakeLists.txt
    README.md
    applications/core/glacier-terminal
    applications/terminal/Basic.colorscheme
    applications/terminal/bashrc
    applications/terminal/booth.py
    applications/terminal/terminal.cpp
    applications/terminal/terminal.h
    desktop/dock/contents/ui/Tile.qml
    desktop/dock/contents/ui/book.svg
    desktop/dock/contents/ui/chat.svg
    desktop/dock/contents/ui/date.svg
    desktop/dock/contents/ui/documents.svg
    desktop/dock/contents/ui/main.qml
    desktop/menu-bar/contents/ui/main.qml
    docs/terminal.md
    packages/changes.json
    packages/terminal.list
    packages/terminal.lock.tsv
    scripts/bootstrap/terminal
    scripts/guest/menu-icons.py
    scripts/guest/packages
    scripts/guest/terminal
    scripts/guest/terminal.py
    scripts/host/classic-icons
    scripts/test/refinement
    scripts/test/repository
    tests/terminal-dock.py
    tests/terminal.cpp
