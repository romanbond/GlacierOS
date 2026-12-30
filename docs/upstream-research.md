# Upstream review — 2026-12-30

These are source and packaging checks. They do not demonstrate guest compatibility.
ARM means ARM64. Unknown means that this review found no verified support.
Keep third-party code outside the source tree. No upstream patches or downloaded themes form part of this baseline.

| Project and source | License and activity | Qt 6 / Plasma 6, ARM, Wayland | Dependencies, risk and decision |
|---|---|---|---|
| [Classical Mac OS X Plasma Themes](https://github.com/DemuthPetr/classical-mac-os-x-plasma-themes) | GPL-3.0 repository, current Plasma 6 work | Upstream tested Plasma 6.8 on Arch Wayland. ARM and Debian versions unverified | Kvantum and decoration assets. High risk from scripts and unclear asset rights. Study appearance only |
| [Kvantum](https://github.com/tsujan/Kvantum/releases) | GPL-3.0+, active releases | Qt 6, Plasma 6, [trixie ARM package](https://packages.debian.org/trixie/qt-style-kvantum), Wayland with version-specific issues | Qt SVG and style plugin run in applications. Medium effort. Test Debian plugin with original SVG after review |
| [B00merang Leopard](https://github.com/B00merang-Project/OS-X-Leopard) | GPL-3.0, legacy scope, current support uncertain | GTK 2/3 only. Architecture-independent theme data. Wayland depends on GTK | GTK engines and old graphics. High porting and asset risk. Replace with original assets |
| [Cairo-Dock](https://github.com/Cairo-Dock/cairo-dock-core) | GPL-3.0+ with file exceptions, upstream Wayland work | GTK, no native Plasma integration. ARM build needs testing. [Layer shell required](https://github.com/Cairo-Dock/cairo-dock-core/blob/master/README_Wayland.md) | Cairo, GTK and plugins. High integration cost and plugin privileges. Use Plasma tasks first |
| [Plasma global themes](https://invent.kde.org/plasma/plasma-workspace) | Maintained KDE, mixed GPL/LGPL and asset licenses | Qt 6, Plasma 6, [Debian ARM](https://packages.debian.org/trixie/arm64/plasma-workspace), Wayland | Plasma, KPackage, QML. Layout scripts can modify user data. Low effort with stock Breeze. Adapt audited settings |
| [Application menu](https://invent.kde.org/plasma/plasma-workspace/-/tree/master/applets/appmenu) | Maintained KDE, GPL/LGPL by file | Qt 6, Plasma 6, [ARM plugin](https://packages.debian.org/trixie/arm64/plasma-workspace/filelist), Wayland client support varies | Session D-Bus and client menu export. Medium effort. Reuse stock widget. Test focus changes and missing exports |
| [KWin](https://invent.kde.org/plasma/kwin) | Maintained KDE, GPL-2.0+ and per-file exceptions | Plasma 6 and Qt 6, ARM via Debian, native Wayland | KWin, QML and JS. Effects access windows. Low effort for built-ins. Reuse Overview and shortcuts before [scripts](https://develop.kde.org/docs/plasma/kwin/) |
| [helloSystem](https://github.com/helloSystem/ISO) | BSD-3-Clause build project, separate component licenses, intermittent activity | [Qt 5/KF5 design](https://github.com/helloSystem/docs/blob/main/developer/architecture.md), no verified Plasma 6, ARM or Wayland path | FreeBSD, Filer and desktop plugins. High porting and bootstrap risk. Study navigation only |
| [ravynOS](https://github.com/ravynsoft/ravynos) | Experimental. [FreeBSD or MIT for new code](https://ravynos.com/faq.html), mixed imported licenses | Separate OS, no Qt 6 or Plasma requirement. ARM is a goal. No verified KWin Wayland path | Darwin, FreeBSD and compatibility layers. High trust and porting cost. Study interaction only |
| [GNOME Sushi](https://gitlab.gnome.org/GNOME/sushi) | GPL-2.0+ with exception, [packaged](https://packages.debian.org/trixie/arm64/gnome-sushi) | GTK and GJS, no Qt or Plasma dependency. ARM yes. Test Wayland activation | Nautilus D-Bus API, GStreamer and parsers. Medium to high effort. Study preview behavior. Isolate untrusted files |
| [KLook](https://github.com/KDE/klook) | GPLv3 per spec, legacy integration | Old Qt Quick and Dolphin patches. No verified Qt 6, Plasma 6, ARM or Wayland path | Patches and obsolete parsers increase risk. High effort. Replace with a supported Dolphin action |

Use [KDE layout scripting](https://develop.kde.org/docs/plasma/scripting/) and [theme interfaces](https://develop.kde.org/docs/plasma/)
before adding a component. Verify per-file SPDX identifiers, fonts and artwork before copying any work.
Review code execution, update channels and file access again before installing any optional plugin.
