# Integration contracts

Use the Mac working tree as the source. Transfer committed files through SSH to a separate guest tree.
Build on the guest filesystem. Use the dedicated share for exchange tests only.
Use project scripts to install package groups and write configuration. Keep an inventory of versions, settings and test results.
Pin the base image by build and SHA-512. Target trixie and its security updates.
Capture exact installed versions after each transaction. An inventory does not guarantee future archive availability.

## Shell behavior

| Component | First integration | Test before extension |
|---|---|---|
| Top panel | Plasma launcher, app menu, tray and clock | Switch active windows. Check menu export, calendar, network, volume, battery and search. Keep local menus for unsupported clients |
| Bottom panel | Plasma icons-only task manager | Launch, pin, switch, minimize and restore. Later test previews, reflections, magnification, indicators, stacks, trash, drag and auto-hide |
| KWin | Overview, virtual desktops and click focus | Test corners, switching, minimize and reduced motion with keyboard and pointer |
| Search | Allow local KRunner sources only | Test applications, files, settings and arithmetic offline. Check provider traffic before enabling additional sources |
| Preview | Pass local selections through a documented action | Test Space and Escape, metadata, image, PDF, text, office, audio and video. Bound decode time and memory |
| Dashboard | Separate Plasma widget group | Test clock, calendar, notes and calculator offline. Require consent for weather and third-party widgets |

Keep each change reversible. Save the current configuration before writing. Reapply each change and check for duplicate panels and bindings.
Use the session bus as the desktop user. Never run a graphical application as root.
