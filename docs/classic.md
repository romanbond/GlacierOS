# Classic menu, browser and Aurora wallpaper

This is a desktop refinement after Phase 7. Phase 8 remains on hold.
The development VM runs Debian ARM64, Plasma Wayland, WebKitGTK and Konsole.
The [2009 Macworld review](https://www.macworld.com/article/198647/safari4-3.html)
and the [Safari 4 interface reference](https://vintageapple.org/macbooks/pdf/Getting_Started_With_Mac_OS_X_Leopard_2010.pdf#page=98)
guided the separate fields, bookmarks row, tabs and curved Top Sites display.

## Controls

Click the Apple mark for system actions, Browser, Terminal and Activity Monitor.
The grid on the right opens the KDE application launcher.
The day and 12-hour clock use the guest time zone. The network icon reports the actual connection type.
Browser and Terminal have separate application menus at the top of the screen.
The panel sends a fixed set of browser commands to the active window through the session message bus.
F10 toggles the browser's local menu if the panel is unavailable.

| Action | Control |
|---|---|
| Open an address or search | Ctrl+L or Ctrl+K |
| Add a tab or close a tab | Ctrl+T or Ctrl+W |
| Add or remove a bookmark | Plus button next to the navigation arrows or Ctrl+D |
| Show Top Sites | Grid button on the bookmarks row |
| Show browsing history | Ctrl+H |

The browser hides the tab bar for one tab by default. Edit changes the Top Sites grid for that page.
Unvisited pages use local illustrations. The browser captures session previews after pages load.
It keeps up to 20 thumbnails and 100 history entries per window in memory.
Top Sites can show local documents and visited pages to anyone who sees the window.
History → Clear History clears the list and the previews. It keeps cookies, bookmarks and tab navigation.
DuckDuckGo remains the search provider. Browser uses the installed WebKitGTK engine and sandbox.
This is a visual and interaction approximation. It does not run Apple's Safari binary.

## Private assets

The Mac keeps the user's mac-os-x-lion-icon-pack/ and Aurora.jpg outside Git.
The [icon importer](../scripts/host/classic-icons) copies 14 named PNG files to the private guest.
The supplied pack is for Lion. It contains no standalone Apple menu mark or matching status icon set.
The [Apple silhouette](https://github.com/FortAwesome/Font-Awesome/blob/6.7.2/svgs/brands/apple.svg)
comes from Font Awesome Free 6.7.2 by Fonticons, Inc. under the
[Font Awesome Free icon license](https://fontawesome.com/license/free) and
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Glacier centers the silhouette and changes its fill for menu selection. The remaining status artwork uses original vector shapes.
Do not package the private assets or screenshots for distribution.

The [wallpaper installer](../scripts/host/classic-wallpaper) verified the SHA-256 digest of the 5120 × 3200 JPEG.
Plasma applied it to the desktop. The guest keeps the original Glacier-Nebula.png for rollback.
The [inventory](../packages/changes.json) records guest paths. The [package record](../packages/classic.lock.tsv) lists 1,416 entries.

## Installation and recovery

Run `scripts/bootstrap/classic` from the Mac in a clean, unlocked Phase 7 development session.
The installer expects the existing Phase 7 recovery record. It restarts Plasma and the Glacier shell.
Without the two optional private inputs a new installation uses bundled icons and the existing wallpaper.
Use `scripts/host/classic-wallpaper` to apply Aurora.jpg alone.
The original configuration and browser copy reside in ~/.local/state/glacier/before-classic/ inside the guest.
To restore the previous background, run the following command in the guest terminal.

```sh
plasma-apply-wallpaperimage "$HOME/.local/share/wallpapers/Glacier-Nebula.png"
```

For a full rollback, see the [recovery procedure](security.md). Keep the Phase 7 copy stopped.

## Verification

The 15 installed desktop entries, three CTest groups, desktop interaction tests and earlier application suite passed.
The browser tests used a local HTML file and an HTTP server on the guest loopback address.
They verified the sandbox, bookmarks, session thumbnails, 6, 12 and 20 tiles, reflections, filtering and tab selection.
I opened a tab from the global File menu.
I launched Browser and Terminal from the Apple menu and verified both after a separate shell service restart.
The final desktop interaction tests passed. The running guest retained the Aurora path and the recorded package inventory.

The Mac keeps screenshots under .local/evidence/ as classic-aurora-menu.png, classic-aurora-browser.png and classic-terminal.png.
The local test logs are classic-full.log and classic-menu.log.

## Failures and limits

The initial GTK launch lacked an SVG loader. Installing librsvg2-common fixed the controls.
Software WebKit rendered a repeating gradient and ignored the initial 3D transforms.
The revised page fills the viewport and uses row transforms with masked reflections.
The VM still uses software rendering for WebKit.
The shell initially passed its overlay setting to Terminal. This removed the title bar.
The shell now clears that setting and launches menu applications in independent user services.
The test restored the standard Terminal window size after the overlay launch.
The existing DrKonqi crash collection service timed out again. It remains a separate issue.
No test used a personal account, public website or destructive system menu command.
This run did not reboot the VM or start any recovery VM.

## Manual check (one minute)

1. Open the Apple menu.
2. Click Terminal.
3. Enter `printf 'Glacier test\n'`.
4. Confirm that Terminal displays Glacier test.
5. Click the Safari compass in the dock to return to Browser.

## Changed paths

Paths start at the GlacierOS repository root.

    .gitignore
    CHANGELOG.md
    README.md
    applications/extended/browser.py
    applications/extended/topsites.py
    desktop/dock/contents/ui/Artwork.js
    desktop/dock/contents/ui/main.qml
    desktop/menu-bar/contents/ui/SystemMenu.qml
    desktop/menu-bar/contents/ui/main.qml
    desktop/shell.cpp
    desktop/spotlight/contents/ui/main.qml
    docs/classic.md
    packages/changes.json
    packages/classic.list
    packages/classic.lock.tsv
    scripts/bootstrap/classic
    scripts/bootstrap/extended
    scripts/bootstrap/refinement
    scripts/guest/classic
    scripts/guest/layout
    scripts/guest/layout.py
    scripts/guest/menu-icons.py
    scripts/guest/packages
    scripts/host/classic-icons
    scripts/host/classic-wallpaper
    scripts/test/refinement
    scripts/test/repository
    tests/browser.py
    themes/icons/index.theme
    themes/icons/menu/apple.svg
    themes/icons/menu/launcher.svg
    themes/icons/menu/search.svg
