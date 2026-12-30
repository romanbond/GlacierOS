# Local changes

## Phase 0

Inspected host resources, UTM 4.7.5 automation and Git. Recorded the architecture, design plan, upstream review,
acceptance tests and recovery procedure. Verified Debian's compressed ARM64 archive with SHA-512.
The phase commit records the exact file inventory. No guest or desktop result belongs to this phase.

## Phase 1

Created Glacier OS Development in UTM. Verified Debian 13.8 ARM64, 8 CPUs, 16 GiB allocation,
128 GiB disk, active VirtIO display, HDA output device and SPICE port. Checked the guest key before SSH access.
Confirmed the Mac-only listener. Disabled root SSH and verified the password requirement for sudo.
Repeated the Qt and Frameworks test after reboot. Tested the VirtFS outbox after the first write failed at the share root.
Recorded 643 package versions. Created the stopped Glacier OS phase1 clone and checked its separate identifier.
The desktop session still needs sound, resize and clipboard checks. No restore rehearsal yet.
