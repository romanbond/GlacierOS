# Development workflow

Keep main local until publication receives explicit approval. Use a separate guest build directory for each Git revision.
Send a Git archive over SSH. Include only tracked files. Avoid synchronization with automatic deletion.
Keep the SSH private key on the Mac. Use the glacier-dev alias for this VM only.
Use a normal user for CMake, Ninja and tests. Use sudo only for package installation and system settings.
Run the repository tests before each commit. Run guest checks again after updates and before each checkpoint.

Use `ssh glacier-dev` or `scripts/host/ssh`. The latter uses only .local/ssh.conf.
The guest account is glacier. The Mac stores its generated console password in .local/console-password with mode 0600.
The password also authorizes sudo. SSH accepts the dedicated key only. Debian already disabled SSH passwords before first login.
The connection script gets the server public key through UTM and refuses to replace a changed key.
The foundation script replaces the initial passwordless sudo rule after testing the connection.

1. Commit the change locally.
2. Run `scripts/host/push` to transfer HEAD into ~/GlacierOS. The transfer preserves unrelated files.
3. Run `scripts/host/ssh 'cd ~/GlacierOS && scripts/build/smoke'`.
4. Compare the reported revision in ~/GlacierOS/.revision with `git rev-parse HEAD`.

The Mac writes files to .local/share. The guest reads /mnt/glacier and writes /mnt/glacier/outbox.
The mount disallows device files, direct execution and set-user-ID programs. The guest and host use different numeric owners.
Run `scripts/host/admin` only with a trusted command. It passes the password on standard input.
The package lock tables record exact Debian versions. The installer resolves current security updates within Debian 13.
Review differences after installation. Do not downgrade security fixes to reproduce an old table.
