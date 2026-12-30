# Phase 6 extended applications

The primary reference is Mac OS X 10.6 Snow Leopard.
The [Snow Leopard guide](https://cdsassets.apple.com/live/6GJYWVAV/user/ma1170_welcome_to_snow_leopard.pdf#page=54)
informed the compact toolbars, source lists, message preview and links between applications.
All nine applications have original dock icons. They run in the Debian ARM64 guest.

## Application decisions and controls

| Application | Implementation | How to use it |
|---|---|---|
| [Browser](../applications/extended/browser.py) | WebKitGTK 4.1 supplies web rendering and its [sandbox](https://webkitgtk.org/reference/webkit2gtk/stable/class.WebContext.html). The GTK window separates the address and search fields. | Ctrl+L selects the address. Ctrl+T opens a tab. Ctrl+D toggles a bookmark. Use Ctrl+F to find text. |
| [Mail](../applications/extended/mailbox_ui.py) | A native three-pane client stores local messages and drafts. Python supplies the email parser and encrypted connections. | Import an EML file or open New Message. Double-click a draft to edit it. Account sets the mail servers. |
| [Calendar](../applications/extended/organizer.py) | A month grid, a small navigation calendar and an agenda share one local event store. | Double-click a date to add an event. Double-click an agenda row to edit it. Import or export ICS files from File. |
| [Contacts](../applications/extended/organizer.py) | The address book has groups, search and a card view. | Create a card or import a VCF file. Email opens a draft. Export saves the selected card. |
| [Music](../applications/extended/media.py) | Qt Multimedia plays local tracks. Mutagen reads artist, title, album and duration. | Import files or folders. Select tracks to add to playlists. Double-click a track to play it. Use Space in the list to pause. |
| [Photos](../applications/extended/media.py) | A thumbnail grid supports albums, favorites, image detail and slideshows. | Import a folder. Double-click an image. Use the arrow keys to browse. Escape returns to the library. Preview opens the selected file. |
| [Activity Monitor](../applications/extended/utilities.py) | psutil samples guest processes, CPU, memory, disk and network use every two seconds. | Sort the table or search for a process. Inspect shows details. Quit Process requests termination after confirmation. |
| [Disk Utility](../applications/extended/utilities.py) | lsblk and psutil report device and volume information. The application also calculates SHA-256 checksums of image files. | Select a mounted volume to open it in Files. Manage Disks opens GNOME Disks for operations that require authorization. |
| [Backup](../applications/extended/backup.py) | The interface controls Borg 1.4 encrypted, dated folder backups. The repository stores shared data once. | Choose the source and destination. Back Up Now creates an archive. Browse Backups lists archives. Verify checks data. Restore uses a new folder. |

A shared [Qt window and data store](../applications/extended/common.py) uses the existing Glacier Aqua style.
The applications need no background indexing service or cloud account.
The [earlier architecture review](architecture.md) identified existing desktop applications and libraries.
The custom interfaces keep the same controls and use maintained libraries for rendering, transfer, media and storage.
The applications leave network and hardware operations to those libraries and the installed system utilities.

## Limits and data handling

Browser starts with local Top Sites links. It loads a site when you select it. Searches use DuckDuckGo.
The browser keeps its GTK menus in the window. Forced GTK menu export hid them on the test Wayland session.
The eight Qt applications use the global menu. WebKit used software rendering on the VM.

Mail supports one account with password or app-password authentication and the email address as the username.
It uses IMAP over TLS on port 993 and SMTP over TLS on port 465. It prompts for the password at use.
It reads up to 50 recent inbox messages of up to 12 MiB each. Local Trash does not remove server messages.
The reader displays text and attachment names. It does not save attachments or offer OAuth login.
The tests used simulated servers and local messages. No live account or outgoing message was involved.

Calendar imports event dates and basic fields. It does not expand recurring events or synchronize with a server.
Contacts imports one value per supported field. Music and Photos store paths and collection membership.
Moving a source file can require another import. Browser data and the local SQLite records use the guest account's storage.
The SQLite database does not encrypt its contents. The [guest inventory](../packages/changes.json) lists the paths.

Backup runs on demand. Choose a separate physical disk for recovery from disk failure.
Borg creates a folder named Glacier Backups at the destination.
The application passes the password through a file descriptor using [Borg's environment settings](https://borgbackup.readthedocs.io/en/1.4-maint/usage/general.html).
Keep the backup password safe. The application does not store it.
[Extraction](https://borgbackup.readthedocs.io/en/1.4-maint/usage/extract.html) uses a fresh folder under the chosen restore location.
No scheduled backup, user archive or disk modification forms part of setup.

## Installation and tests

Run [scripts/bootstrap/extended](../scripts/bootstrap/extended) from the Mac with a running Phase 5 Wayland session.
The installer checks the stopped Phase 5 copy record and transfers the committed source.
The [package inventory](../packages/extended.lock.tsv) contains 1,404 installed package records.
The [desktop installer](../scripts/guest/extended.py) preserves explicit file associations and custom dock layouts.
It saves the earlier configuration in ~/.local/state/glacier/before-extended/.
For full rollback, use the stopped Glacier OS phase5 copy and the [recovery procedure](security.md).

Run [scripts/test/extended](../scripts/test/extended) in the guest.
The test includes the earlier application, desktop and Quick Look checks.
The [browser test](../tests/browser.py) loaded a file and a temporary HTTP page on the guest loopback address.
It verified page history, tabs, bookmarks and the WebKit sandbox.
The [application tests](../tests/extended.py) use temporary storage and synthetic records.
They verified local mail, simulated IMAP and SMTP, calendar and contact edits, ICS and vCard exchange, silent WAV playback and photo display.
They checked process samples and the mounted startup volume without terminating a process or writing a disk image.
Borg verified two encrypted archives. Restoring the earlier file preserved the newer source file.

The first calendar test found that Qt destroyed the input fields before the code read their values.
The shared dialog now collects values before it closes. The Calendar and Contacts save tests passed.
One offscreen test timed out when stopping a paused player. The revised test checks pause, resume and playback through the end of the file.
The VM lacks the NVIDIA acceleration library. The silent WAV test does not verify audible output.
The existing DrKonqi crash collection service reached its time limit before this phase.
No test used an external mail account, a public website, physical storage operations or real user media.

## Manual review (about 1 minute)

1. Open Calendar from the dock.
2. Click New Event.
3. Enter `Review` in Title.
4. Click Save.
5. Confirm that the event appears in today's agenda.

## Recovery and restart

UTM created a separate stopped copy named Glacier OS phase6 at revision e42db68.
I restarted only Glacier OS Development. The login screen and SSH connection worked.
I used the one-time desktop login test and restored the normal login settings.
The full scripts/test/extended run passed after the restart.
The system and user service checks showed no failed units.
I opened Calendar from the dock and verified its window and global menu.
I did not boot the recovery copy. The restore test used temporary Borg archives.

An earlier browser test removed its temporary profile before a new tab finished loading.
The test now waits for that tab. One run reported a GLib connection warning during shutdown.
The last run reported software rendering and passed without the connection warning.

The Mac stores the recovery record in .local/evidence/phase6.clone.
The local screenshot .local/evidence/phase6.png shows Calendar after the restart.
The individual screenshots use .local/evidence/phase6-<application>.png.
The test screenshots in .local/evidence/extended/ use sample data.
Git excludes the screenshots and recovery record.

## Source inventory

These paths start at the GlacierOS repository root.

    CHANGELOG.md
    README.md
    applications/core/files.cpp
    applications/extended/backup.py
    applications/extended/browser.py
    applications/extended/common.py
    applications/extended/icons/backup.svg
    applications/extended/icons/browser.svg
    applications/extended/icons/calendar.svg
    applications/extended/icons/contacts.svg
    applications/extended/icons/disks.svg
    applications/extended/icons/mail.svg
    applications/extended/icons/monitor.svg
    applications/extended/icons/music.svg
    applications/extended/icons/photos.svg
    applications/extended/mailbox_ui.py
    applications/extended/main.py
    applications/extended/media.py
    applications/extended/organizer.py
    applications/extended/utilities.py
    docs/phase-6-review.md
    docs/roadmap.md
    packages/changes.json
    packages/extended.list
    packages/extended.lock.tsv
    scripts/bootstrap/extended
    scripts/guest/extended
    scripts/guest/extended.py
    scripts/guest/packages
    scripts/recovery/checkpoint
    scripts/test/extended
    scripts/test/repository
    tests/browser.py
    tests/extended.py
