# 0001 — Native development platform

Decision for the first VM, 2026-12-30. The Mac reports macOS 27.2.1, Apple M5 Max, 18 cores,
128 GiB RAM, hardware virtualization and about 950 GiB of free space. UTM 4.7.5 is installed.
Git starts on an empty main branch without a remote. No host package installation is necessary.

| Criterion | QEMU with Apple Hypervisor | Apple Virtualization |
|---|---|---|
| CPU and disk | Native aarch64, UEFI, VirtIO disk | Native ARM64, EFI Linux boot and VirtIO |
| Desktop | SPICE display, dynamic resolution with guest tools, optional VirGL | Linux display support. UTM documents Apple dynamic resolution for macOS guests |
| Integration | SPICE clipboard, VirtFS, QEMU guest agent | Linux clipboard on recent hosts, VirtioFS, fewer QEMU device controls |
| Recovery | Stop and clone. Verify the copy separately | Plan a stopped copy. Do not assume Linux snapshots |
| Risks | Virtual GPU and guest compositor behavior can vary | Limited Linux GPU and resize options for this test |

Choose QEMU with hardware virtualization. Use a VirtIO GPU. Start with the OpenGL variant if it boots reliably.
Test software rendering if the accelerated display fails. Do not change global UTM preferences.
Measure actual behavior in the guest. The comparison gives capabilities, not benchmark results.

Use AppleScript for creation and directory registration. Use the installed utmctl for status, startup and cloning.
The local UTM.sdef exposes no direct sound or clipboard switch in this version. Check the resulting configuration.
See [scripting](https://docs.getutm.app/scripting/scripting/), [Linux integration](https://docs.getutm.app/guest-support/linux/),
[display](https://docs.getutm.app/settings-qemu/devices/display/), [resize](https://docs.getutm.app/guest-support/dynamic-resolution/)
and [clipboard](https://docs.getutm.app/guest-support/sharing/clipboard/).

Use Debian's [generic ARM64 image](https://cloud.debian.org/images/cloud/trixie/20261217-2695/) with the full Linux kernel.
Use a local [NoCloud seed](https://docs.cloud-init.io/en/latest/reference/datasources/nocloud.html) for first boot.
This file supplies initial settings without a network installation service. Use the same package lists on later x86-64 test machines after validation.
