# Phase 3 review — 2026-12-30

The ARM64 development VM now uses Glacier Aqua on Plasma 6.3.6 and KWin Wayland.
The [gallery](../applications/gallery/gallery.cpp) is a native Qt application.
Use the application launcher to open **Glacier Component Gallery**.

## Manual review (about 2 minutes)

1. Click **Graphite** and confirm that the active controls change from blue to gray.
2. Enter `progress` in **Search controls** and confirm that the Progress page opens.
3. Click **Pause** and confirm that the stripes stop moving.
4. Click **Windows** and open the sample dialog. Confirm that Escape closes it.
5. Select **Artwork** and move the pointer across the cursor samples.

Ctrl+1 through Ctrl+5 select the five pages. Ctrl+F selects the search field.
Use Tab to inspect focus and the arrow keys to change selections. Use the footer to check disabled states and contrast.
The palette, motion and contrast switches affect the gallery. They do not change all desktop applications.

## Verification

| Check | Result |
|---|---|
| Debian 13 ARM64 | The installer recorded 1,255 package versions. The six requested packages appear in the inventory |
| Qt 6.8.2 | CMake and Ninja compiled the style, gallery, frame and wallpaper tool. The Qt click, palette and progress tests passed |
| KWin | A separate virtual Wayland session loaded org.glacier.frame before desktop activation. The live compositor reported that plugin after restart |
| GTK 3 | The settings API reported Glacier for the theme and icons. GTK 4 and application-specific styles remain outside this test |
| Scale | 13 captures at each of 100%, 150% and 200% passed file, size and sample difference checks. These use Qt scale factors on one virtual display |
| Persistence | A second setup run retained the selected theme. The guest restarted at the login screen. Plasma, SSH and the guest agent ran without failed units |
| Recovery | UTM reported the separate stopped Glacier OS phase3 copy. The original development VM runs with automatic login off |

The guest reported OpenGL rendering through virgl and ANGLE. Startup took 6.624 seconds in the last systemd measurement.
The separate test compositor reported an OpenGL query cleanup warning on exit. It produced all expected samples.
The checks do not establish hardware monitor transitions, all combinations of assistive technology, or pixel matches against historical screenshots.

## Screenshots on the Mac

The ignored .local/evidence/aqua-final.png shows the desktop after restart.
The directories .local/evidence/aqua-1, .local/evidence/aqua-1.5 and .local/evidence/aqua-2 contain all 39 gallery captures.
Files 0–4 show Aqua. Files 5–9 show Graphite. Files 10–12 show disabled, high contrast and reduced motion samples.
No proprietary Apple graphics or screenshots appear in Git.

## Implementation choices

The [2009 review](https://arstechnica.com/gadgets/2009/08/mac-os-x-10-6/) and
[Snow Leopard guide](https://cdsassets.apple.com/live/6GJYWVAV/user/ma1170_welcome_to_snow_leopard.pdf) guide the visual hierarchy.
The new [Qt style](../themes/qt/aqua.cpp) extends Fusion through
[QProxyStyle](https://doc.qt.io/qt-6/qproxystyle.html). It handles control states in code.
The Debian Kvantum install simulation added a Qt 5 dependency set. This build uses the existing Qt 6 stack.
No Kvantum theme or external theme installer runs. Breeze supplies fallback icons and cursors.
The window frame uses the installed KDecoration3 library. Applications that draw their own frames can retain those frames.
The [original wallpaper generator](../themes/wallpapers/sky.cpp) renders a deterministic 3840 × 2160 star field.

The top panel uses a silver SVG and the existing global menu. The bottom panel still uses Plasma tasks.
The classic dock, interaction work and broader application customization remain in later phases.

## Installation and recovery

Run `scripts/bootstrap/aqua` on the Mac from a committed checkout with the Phase 2 checkpoint and a running Plasma session.
The script transfers source, installs the package group, builds in Debian and checks the isolated compositor.
It installs the plugins, applies the user settings and runs the capture tests. Reopen existing applications to load the style.
The [machine record](../packages/changes.json) lists installation paths.
Use `git show --name-only --format= HEAD` at the Phase 3 commit for the source inventory.

To restore the previous appearance, log out of Plasma. Review the saved settings before replacing current preferences.
After approval, run `scripts/host/ssh 'cd ~/GlacierOS && scripts/recovery/appearance'` on the Mac.
The script archives the current configuration and restores the saved copies. It leaves the new plugins and gallery installed.
The restoration script passed syntax checks. A full restore rehearsal remains open.
Use the [stopped VM recovery steps](security.md) for a complete rollback.
