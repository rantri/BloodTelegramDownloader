# Troubleshooting

[Documentation](README.md)

On Windows, select a queue row to see its status and error. In a terminal,
read the error above the prompt. To see the exit code immediately after a
command, use `$LASTEXITCODE` in PowerShell or `echo $?` in a Linux shell.
The [CLI reference](cli-reference.md) lists all exit codes.

## Check the installation

Run these commands from `dist` or the extracted app folder.

**Windows PowerShell**

```powershell
./BloodTelegramDownloader.exe --version
./BloodTelegramDownloader.exe doctor
```

**Linux**

```sh
./BloodTelegramDownloader --version
./BloodTelegramDownloader doctor
```

A successful check prints the app version and a line like `TDLib 1.8.73 ready`.
The `doctor` command checks the local Telegram library without signing in or
testing your network connection.

If you see **Cannot load TDLib** or **TDLib did not return its version** (exit 1),
restore the matching `tdjson.dll` on Windows or `libtdjson.so` on Linux beside
the executable. Keep both files from the same [installation](installation.md).
Windows may also need the [Visual C++ x64 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).
The desktop window requires Windows x64. On Linux, use the CLI.

## Sign-in problems

| Symptom | What to check |
| --- | --- |
| **Interactive input requires a terminal** (exit 130) | Open PowerShell or a Linux terminal and run the command directly. Redirecting standard input prevents interactive sign-in. |
| Invalid setup details (exit 2) | Check the numeric API ID, 32 hexadecimal digits of the hash and international phone number against [Telegram setup](telegram-setup.md). |
| **An account is already configured** or **Account required** (exit 3) | Try `login` if you configured this account before. Otherwise run `configure` and then `login`. Use the same OS user and account directory each time. On Linux, check the [profile permissions](security.md). |
| No code arrives | Check Telegram on an already signed-in device and check the requested email inbox if prompted. Use the latest code for the downloader's sign-in. If Telegram requests a wait, pause before trying again. |

If the saved details are wrong or the session is damaged, follow the
[local reset procedure](telegram-setup.md#change-accounts-or-reset-the-local-session).
A reset removes the saved profile and cache.

## Account in use

**Another instance is using this account** (exit 7) means another operation
holds the account lock. On Windows, closing the window during a download
hides it in the system tray. Double-click its icon to see the queue. Wait
for active jobs to finish, or choose **Exit** to cancel them and allow cleanup.
Close any other active CLI operation before retrying. Leave the Windows
`account.lock` file in place. Linux locks the directory directly.

## Link or post rejected

For **invalid arguments or link** (exit 2), copy the direct HTTPS post link.
Use `t.me` or `telegram.me` and quote the link and folder separately.
Invitation links, comment links and URL fragments are unsupported.
See [supported link examples](downloading.md).

For exit `4`, read the reason on stderr or select the failed queue row.
The same code covers several different problems.

| Error message | What to check |
| --- | --- |
| Post not found. | Open the link in Telegram with the same account. A deleted message or lost channel access can prevent lookup. |
| Telegram returned a different post. | Copy the link again from the exact video, especially in an album. |
| This post does not contain a supported video. | Choose a video message, or a document or animation with a `video/` MIME type. |
| Secret or disappearing media is unsupported. | These items are excluded. Ask the owner for a regular video they permit you to save. |
| Telegram did not return a valid video file ID and size. | Telegram must return a valid file ID and a known positive size. |
| Telegram denied access to this post or file. | Stop retrying and ask the owner for an authorized copy. |

If a private chat is unknown to the session, the app can [check the chat
lists and retry the lookup](downloading.md#check-whether-the-post-can-be-saved)
once. This cannot grant access. A disabled **Save As** in Telegram Desktop
alone does not predict whether Telegram will deliver an ordinary video.

## Storage or file size error

For exit 5, check that your destination already exists and you can write
to it. Allow room for both the TDLib cache and the destination copy, which
may be on different drives. Check the [account directory](security.md) too
if the error occurred during setup or logout. Keep it on a writable local
filesystem and avoid symbolic links or junctions.

If two jobs target the same replacement path, wait for the first to finish
or turn off replacement. An incomplete or incorrectly sized file also fails
this check. Retry after resolving the problem. Leave any `.partial` file
alone while downloads are active.

## Telegram flood waits and timeouts

**Telegram is unavailable or requested a wait** (exit 6) covers rate
limits, temporary service errors and timeouts. The app uses the same
message for Telegram's `FLOOD_WAIT` and `429` responses. It does not show
a countdown. Keep your saved account and pause retries. If Telegram
indicates a wait duration, allow that time to pass before trying again.

If the connection dropped, reconnect before retrying. During `login`, the app
allows 90 seconds for the next sign-in update. Downloads allow 60 seconds
for the session to open and three minutes without progress while resolving
a post or transferring a file. A long transfer can continue
as long as the received byte count keeps increasing.

## Cancellation and retry

A job at 100% may still be **Saving**. Wait for **Complete** or the final
path on standard output. **Cancelled** (exit 130) can follow **Ctrl+C**,
a cancelled prompt or a stopped job. On Windows, select a failed or
cancelled row and choose **Retry selected** to create a new job.
See the [desktop guide](gui-guide.md).

## What to share

Include the OS and architecture, app version, `doctor` result, exit code,
redacted error text and the step that failed. Describe the link type and
use a made-up example. Remove personal paths, filenames, private links,
phone numbers and account details. Never attach the profile, TDLib data,
verification codes, passwords or downloaded media.
