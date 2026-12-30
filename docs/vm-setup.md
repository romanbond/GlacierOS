# VM specification

Use [decision 0001](decisions/0001-platform.md). The target is Glacier OS Development.
Allocate 8 virtual cores, 16384 MiB RAM and a sparse 128 GiB disk. Use aarch64, UEFI, VirtIO, hardware virtualization,
shared NAT, dynamic display resolution, audio, clipboard and one exchange directory at .local/share.
Use Debian 13 generic ARM64 build 20261217-2695. Check the compressed archive against packages/debian.sha512 before extraction.
The hash comes from [Debian SHA512SUMS](https://cloud.debian.org/images/cloud/trixie/20261217-2695/SHA512SUMS) over HTTPS.
This is a checksum check, not an independent signature check.
Do not reuse an existing VM by name. Record its new identifier for subsequent actions.

## Actual configuration and first boot

The first boot used UTM Shared mode. The Mac reported `No route to host` for both private IP families.
The guest had a DHCP lease, working outbound access and a listening SSH service. No host security setting changed.
Use UTM Emulated VLAN with NAT and one TCP forward from 127.0.0.1:52222 to guest port 22.
The network mode does not emulate the CPU. The VM still uses native ARM64 virtualization.
The initial VM had no sound card. The device script adds Intel HDA output using the existing SPICE audio backend.
See [UTM 4.7.5 arguments](https://github.com/utmapp/UTM/blob/v4.7.5/Configuration/UTMQemuConfiguration+Arguments.swift).
The VM imports a sparse raw disk and a separate CIDATA seed. The seed contains only a public login key and initial settings.

### New installation only

1. Run `scripts/host/prepare` in a clean checkout. Check the archive result.
2. Run `scripts/host/create` once. Inspect the returned configuration and loopback binding.
3. Run `scripts/host/utm start` and wait for `scripts/host/utm ip-address` to report the guest IP.
4. Run `scripts/bootstrap/foundation` after cloud-init completes.
5. Run `scripts/host/alias` to append the alias to ~/.ssh/config once.

### Recovery point

1. Run `scripts/host/admin 'systemctl poweroff'`.
2. Wait for `scripts/host/utm status` to report stopped.
3. Run `scripts/recovery/checkpoint phase1`.
4. Run `scripts/host/utm start`.
5. Verify a fresh connection with `ssh glacier-dev hostname` after boot.

The local identifier in .local/vm-id selects the development VM. Never substitute a different VM.
Do not start a checkpoint alongside the development VM. Both would use the same host port.
