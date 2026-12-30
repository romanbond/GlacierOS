# Acceptance record

| Phase | Required evidence | Status |
|---|---|---|
| 0 Research | Host inventory, platform decision, upstream review, repository checks and local commit | Complete, e420ce0 |
| 1 VM | Verified media, ARM boot, resources, private network, key login, development build, integration checks and stopped copy | 41b44b0. Boot, packages, SSH, build, share and stopped copy verified |
| 2 Desktop | Plasma 6 login, menu and task panel, repeat setup, renderer and performance records, screenshots, recovery copy | [Baseline captured](phase-2-review.md). Manual integration checks open |
| Review | User accepts desktop baseline | Owner authorized Phase 3 |
| 3 Visual system | Shared controls, gallery, decorations, icons, GTK, scaling and accessibility checks | [Foundation and gallery verified](phase-3-review.md) |
| 4 Interaction | Global menu, dock, overview, spaces, shortcuts, preview, local search and widgets | [Implemented in the development VM](phase-4-review.md) |
| 5 Core applications | File manager, preferences, terminal, editor, calculator and preview workflows | [Core applications installed and tested](phase-5-review.md) |
| 6 Other applications | Online tools, media, personal data, monitoring, disks and tested backup | [Installed and tested locally](phase-6-review.md) |
| 7 Refinement | Security, power, speed, accessibility, compatibility, update and restore tests | [Development VM checks and limits](phase-7-review.md). Owner review pending |
| 8 Distribution | License review, reproducible packages and clean installation on both architectures | Blocked until desktop maturity |

Use [test procedures](../tests/README.md). Record failures separately from untested items.
