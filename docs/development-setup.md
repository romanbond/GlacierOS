# Development workflow

Keep main local until publication receives explicit approval. Use a separate guest build directory for each Git revision.
Send a Git archive over SSH. Include only tracked files. Avoid synchronization with automatic deletion.
Keep the SSH private key on the Mac. Use the glacier-dev alias for this VM only.
Use a normal user for CMake, Ninja and tests. Use sudo only for package installation and system settings.
Run the repository tests before each commit. Run guest checks again after updates and before each checkpoint.
