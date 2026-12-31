# Account and download security

[Documentation](README.md)

Keep the account directory private. It contains the credentials and session
data used to access Telegram. Choose a separate destination for videos you
want to keep.

## Where account data lives

| Platform | Account directory | Profile protection |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%\BloodTelegramDownloader` | The directory grants access to the current Windows user. Windows Data Protection API (DPAPI) encrypts `profile.dpapi` for that user. |
| Linux | `$XDG_DATA_HOME/BloodTelegramDownloader` when the variable is an absolute path, otherwise `~/.local/share/BloodTelegramDownloader` | The directory uses mode `0700`. The **plaintext** `profile.json` uses mode `0600`. Only the owner has ordinary file permissions. |

The profile contains your API ID, API hash, phone number and a randomly
generated 32-byte key for Telegram's TDLib database. The app passes that key
to TDLib and stores the database and cached files under `td/`. Treat cached
videos as readable files. On Linux, use encrypted storage if you need
protection against offline access to the disk.

- Enter credentials only at the [local setup prompts](telegram-setup.md).
  The app excludes verification codes and two-step passwords from the profile.
- Keep the executable and its adjacent TDLib library in a trusted folder.
  Anyone who can replace either file can affect the program you run.
- Avoid shared or synced account directories. The app rejects symbolic links
  at the account directory or its `td/` subdirectory. Windows also rejects junctions.
- Use the same operating system account for setup and downloads. One process
  at a time can use the profile. See [account lock troubleshooting](troubleshooting.md#account-in-use).

## What a download leaves behind

Save only videos you have permission to download. The app can request ordinary
videos when Telegram Desktop disables **Save As**. It stops if Telegram refuses
the transfer and excludes temporary and secret media. For a missing private
post, TDLib may load the signed-in account's [chat lists](downloading.md#check-whether-the-post-can-be-saved).

TDLib caches downloaded media locally.
The app copies the data to a temporary `.partial` file in your chosen folder,
checks the byte count, flushes the file and moves it into place. Open files
only from sources you trust.

By default a [name collision](file-naming.md) adds a number to the new file.
Use `--overwrite` or **Replace an existing file after the download succeeds**
only when you intend to replace the existing file. The app requests removal
of cached media when a transfer ends. A crash or interruption can leave
cached media or a partial file behind.

## Remove access

1. Let active work finish or cancel it, then wait for the queue to become idle.
2. Use **Forget local account** or [run `logout`](telegram-setup.md#change-accounts-or-reset-the-local-session).
   This removes the profile and the entire `td/` directory, including cached media.
   Files saved elsewhere remain in place.
3. Open **Settings → Devices** in Telegram to terminate the matching session
   on Telegram's servers. If you suspect exposure, do this immediately from
   a trusted device and review the other active sessions.

Review any backups separately. Closing the window or deleting the executable
leaves the saved account in place.

## Report a problem safely

Follow the [diagnostic checklist](troubleshooting.md#what-to-share).
Keep account files, login codes, passwords, private links and real media
out of repositories, screenshots and issue reports.
