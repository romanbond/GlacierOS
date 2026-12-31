# Glacier OS

Glacier OS uses Debian 13 and KDE Plasma 6 to build a local desktop with the interaction model of Mac OS X 10.6.
This repository contains development tools and design records. It does not contain an OS release.

[Finder and desktop](docs/finder.md) · [Terminal and Dock](docs/terminal.md) · [Classic menu and browser](docs/classic.md) · [Phase 7 refinement](docs/phase-7-review.md) · [Phase 6 applications](docs/phase-6-review.md) · [Phase 5 applications](docs/phase-5-review.md) · [Phase 4 desktop and shortcuts](docs/phase-4-review.md) · [Phase 3 gallery and checks](docs/phase-3-review.md) · [Phase 2 review](docs/phase-2-review.md) · [Phase status and tests](docs/roadmap.md) · [VM setup](docs/vm-setup.md) · [Developer workflow](docs/development-setup.md) · [Recovery](docs/security.md)

Read the [vision](docs/vision.md), [architecture](docs/architecture.md), [technical design](docs/technical-design.md),
[visual specification](docs/design-system.md) and [upstream review](docs/upstream-research.md) before changing the desktop.

The Mac holds the Git history. The guest runs the Linux tools. Keep private files in the ignored directory `.local/`.
Run `scripts/test/repository` from the repository root. See [change history](CHANGELOG.md) for verified work.
