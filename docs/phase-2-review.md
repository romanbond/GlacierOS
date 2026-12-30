# Phase 2 review — 2026-12-30

The development VM runs Debian 13.8 ARM64 and Plasma 6.3.6. The Mac holds local Git commits.
Use UTM to open **Glacier OS Development**. Leave **Glacier OS phase1** and **Glacier OS phase2** stopped.
Sign in as `glacier`. The Mac stores the generated password in `.local/console-password` under the repository root.
The Mac SSH alias is `ssh glacier-dev`. The connection uses only the private key.

## Verified results

| Check | Observation |
|---|---|
| Boot after configuration | 2.271 s on restart and 6.361 s after the stopped copy. systemd excludes UTM and firmware startup |
| Desktop login | 1.219 s from the session scope to the Plasma service. This measures service readiness |
| Idle | 819.6 MiB RAM excluding available memory. 0.21% CPU across eight CPUs over 10 s after a 60 s idle period |
| Dolphin launch | 281, 253 and 245 ms to D-Bus window registration. Median 253 ms |
| Overview | Five activations took 64–144 ms. Five releases took 316–354 ms. D-Bus polling includes command overhead |
| Rendering | KWin Wayland with OpenGL 2.1, Mesa virgl and ANGLE on Apple M5 Max. XWayland started |
| Integration | SSH and guest agent active. NetworkManager connected. VirtFS read and outbox write passed. Qt 6 and KF6 test passed |
| Desktop | The top menu changed between Dolphin and Konsole. Window minimization and Overview worked. Repeated setup kept two panels |
| Recovery | UTM reported separate stopped copies. The Phase 2 copy retained the correct share and loopback forward. The development VM returned to SDDM with no failed services |

These are initial VM measurements. Window registration and service readiness precede some rendering work.
The test does not measure individual frame times. The first network change caused a 120 s wait.
The [network fix](security.md) removed that wait. No forced stop occurred.

## Screenshots

The ignored directory `.local/evidence/` contains these 1920 × 1080 captures on the Mac.

| File | View |
|---|---|
| stock.png | Original Debian Plasma session |
| desktop.png | Dolphin, global menu and dock |
| konsole.png | Konsole and its exported menus |
| idle.png | Desktop after minimization |
| overview.png | KWin Overview |
| scale2.png | Dolphin at 200% scale |

## Open checks

SPICE reported a muted audio stream. The guest accepted silent playback. Audible Mac output remains unverified.
The clipboard agent ran. A two-way Mac clipboard check remains open.
The SPICE agent queried the GNOME Mutter interface, which KWin does not provide.
The guest changed resolution and scale successfully. Automatic window resizing remains unverified.
A separate restore rehearsal and a native X11 comparison remain open.
Keep Breeze and the standard Plasma task widget until the owner reviews this baseline.
See the [Aqua plan](design-system.md) for the next phase.

## File inventory

Use `git diff-tree --root --no-commit-id --name-only -r REVISION` for the exact repository paths in each phase.
The [change record](../packages/changes.json) identifies the host and guest configuration paths.
The Mac also holds the private image, seed, key, host key record, SSH configuration, logs and screenshots under .local/.
The guest holds the working copy in /home/glacier/GlacierOS and captures in /home/glacier/evidence.
