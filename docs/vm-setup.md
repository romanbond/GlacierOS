# VM specification

Use [decision 0001](decisions/0001-platform.md). The target is Glacier OS Development.
Allocate 8 virtual cores, 16384 MiB RAM and a sparse 128 GiB disk. Use aarch64, UEFI, VirtIO, hardware virtualization,
shared NAT, dynamic display resolution, audio, clipboard and one exchange directory at .local/share.
Use Debian 13 generic ARM64 build 20261217-2695. Check the compressed archive against packages/debian.sha512 before extraction.
The hash comes from [Debian SHA512SUMS](https://cloud.debian.org/images/cloud/trixie/20261217-2695/SHA512SUMS) over HTTPS.
This is a checksum check, not an independent signature check.
Do not reuse an existing VM by name. Record its new identifier for subsequent actions.
