# Move from the C# TelegramDownloader

[Documentation](README.md)

You can try BloodTelegramDownloader alongside the
[original Windows app](https://github.com/rantri/TelegramDownloader/tree/f3309a32c9335554f29a09576af2b7b9a07c5e3a).
Keep your existing videos where they are. **Sign in separately in the Blood
app.** Each app maintains its own Telegram session and account files.

## First run

1. [Install the Blood app](installation.md) in its own directory. Keep its
   executable, TDLib library and license files together.
2. In PowerShell, run `./BloodTelegramDownloader.exe doctor` from that directory.
   This checks the library without signing in.
3. Follow [Telegram setup](telegram-setup.md) using your own API ID, API hash
   and phone number. Use **Set up account** and **Sign in**, or run
   `configure` followed by `login`. Leave the C# profile and Telegram Desktop
   session files in their original locations.
4. [Download a video](downloading.md) you have permission to save into an
   existing folder. Leave replacement off on your first run. Check the final
   path and play the saved file before changing your scripts.

## What changes

| Area | C# version | Blood version |
| --- | --- | --- |
| Platforms | Windows x64 desktop and CLI | Windows x64 desktop and CLI, plus a Linux x86-64 CLI with glibc |
| Distribution | Single executable with bundled .NET runtime | Native executable with sibling `tdjson.dll` or `libtdjson.so` |
| Telegram client | WTelegramClient | TDLib through its JSON API |
| Desktop **Save As** disabled | Requests the video using your account | Also attempts an ordinary video download using your signed-in account. A Telegram refusal returns code `4`. |
| Media detection | Video MIME type or Telegram video attribute | Video messages, plus documents and animations with a `video/` MIME type |
| Disk space | Streams to a temporary file in the destination | TDLib caches the video first. Allow space for the cache and destination copy |
| Long names | Limit of 180 UTF-16 code units | Limit of 180 UTF-8 bytes before collision numbering. Long Hebrew or other multibyte titles may be shorter |

The [C# gateway](https://github.com/rantri/TelegramDownloader/blob/f3309a32c9335554f29a09576af2b7b9a07c5e3a/src/TelegramDownloader.Core/TelegramGateway.cs),
[Blood media checks](../media.blood) and [queue](../queue.blood) show where the
two clients differ. For source builds, see [build and release](build-and-release.md)
for the Blood and Clang requirements.

## Update scripts and shortcuts

Change the executable path from `TelegramDownloader.exe` to
`BloodTelegramDownloader.exe`. The [download command](cli-reference.md) keeps
the C# 2.0 argument order. Pass a direct post link and an existing destination
folder. Update older scripts that pass a full filename. Standard output still
contains the completed absolute path, and progress goes to standard error.
Use the returned path to account for [name changes and collisions](file-naming.md).
The numeric [exit codes](cli-reference.md#exit-codes) carry over from 2.0.
For code `4`, read the [error message](troubleshooting.md#link-or-post-rejected)
to distinguish a missing post, an unsuitable video or a refused transfer.

The [Windows desktop queue](gui-guide.md) still runs up to three jobs and
keeps retries on separate rows. Finish active work in the old app before
switching. Pending rows do not transfer between applications.

## Keep account data separate

Windows stores the C# account under `%LOCALAPPDATA%\TelegramDownloader`.
The Blood app uses `%LOCALAPPDATA%\BloodTelegramDownloader` and protects its
profile with Windows DPAPI. On Linux, the profile is **plaintext** in a private
directory and contains the TDLib database key. Review [account storage](security.md)
before including either profile or its cache in backups.

To return to the C# app, reopen it with its existing account. To remove the
Blood app's local profile and cached data, run its `logout` command or choose
**Forget local account**. Keep videos outside the app's account directory.
To revoke a Telegram authorization, select the corresponding session under
**Settings → Devices** in Telegram.
