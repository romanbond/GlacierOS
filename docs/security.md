# Security and recovery

Use private NAT with only a loopback SSH forward. Never bind the forward to a LAN address. Check the guest address and SSH host key through UTM.
Keep root SSH access off. Lock initial account passwords. Verify key access in a fresh connection before disabling password authentication.
Keep a guest console recovery path. Limit elevated commands to installation and service management.
Keep the project key, SSH host records, VM media, package logs and screenshots private. Do not share the Git tree or the home directory.
Copy only non-sensitive test text through SPICE. Disable clipboard sharing when working with sensitive data.

## Checkpoint

1. Record the Git revision, package inventory and guest test results.
2. Shut down Debian cleanly.
3. Check for the stopped state with utmctl.
4. Clone the dedicated VM under a unique phase name.
5. Verify that UTM lists a distinct identifier and a stopped copy.

A clone on the same Mac protects against configuration errors. It cannot protect against loss of the Mac.
Keep only one instance running because copies contain the same credentials, host keys and machine identity.

## Restore rehearsal

1. Stop the development VM.
2. Clone the checkpoint into a new test VM.
3. Inspect the new VM's networking and directory mapping before startup.
4. Boot the test VM alone and verify the host key, login, packages and desktop.
5. Stop the test VM and record the result before restarting the development VM.

Keep the original and checkpoint intact. Obtain approval before deletion or replacement.
If only the desktop fails, use SSH to inspect the user journal and restore saved panel settings after logout.
If SSH also fails, use the guest console or the stopped copy.
