# BloodTelegramDownloader

A [Blood](https://github.com/anomalyco/blood) port of
[rantri/TelegramDownloader](https://github.com/rantri/TelegramDownloader/tree/f3309a32c9335554f29a09576af2b7b9a07c5e3a).
Save the original video from one Telegram post to an existing folder. Use the
desktop window on Windows x64 or the command line on Windows and Linux x64.

The app validates direct public, private and topic links, checks the exact
message ID, and handles one video at a time per link, including album links.
It uses your own Telegram account. Save only media you have permission to
download. A missing post, a post that Telegram marks as unsavable, or a
document without a video MIME type is rejected.

## Build

Install **Blood 0.0.28** from the
[official release](https://github.com/anomalyco/blood/releases/tag/v0.0.28).
Blood is pre-alpha and this project pins that version. Building needs Clang
16 or later and internet access for a checksum-verified TDLib 1.8.73 library.

**Windows 10/11 x64** requires PowerShell 7.4+, Visual Studio Build Tools
with Desktop development with C++, the Windows SDK, Clang and lld-link.
See [Blood on Windows](https://github.com/anomalyco/blood/blob/dev/docs/windows-bootstrap.md).
In a Developer PowerShell with Blood on PATH, from the repository root, run

```powershell
blood --version
./scripts/build.ps1
./dist/BloodTelegramDownloader.exe doctor
./dist/BloodTelegramDownloader.exe gui
```

**Linux x86-64** requires glibc, Bash, curl, tar and sha256sum.

```sh
export PATH="$HOME/.blood/bin:$PATH"
./scripts/build.sh
./dist/BloodTelegramDownloader doctor
./dist/BloodTelegramDownloader --help
```

Keep the executable, its sibling `tdjson.dll` or `libtdjson.so`, and the
licenses in `dist` together. Use a trusted directory. On another Windows PC,
install the [Visual C++ x64 redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe)
if needed. No .NET, Python, Node.js or Blood runtime is required.
The `doctor` command checks that the native library can initialize and
report its version without signing in.

## Sign in

1. Obtain your own API ID and hash from [my.telegram.org/apps](https://my.telegram.org/apps).
2. Open the Windows executable and choose **Set up account**, then **Sign in**.
   For the CLI, run `configure`, then `login`, as shown below.
3. Enter your number with the international prefix. Complete the Telegram
   verification code, email challenge or two-step password if requested.
   Enter secrets only in the local prompts. Redirected input is rejected.

This app has its own session, separate from Telegram Desktop and the C# version.

## Download

On Windows paste a link, choose a folder, then click **Add download**.
Three jobs can run together. Later jobs wait in order. Select a row for
details, cancellation or retry. Closing a busy window hides it to the tray.
Double-click the tray icon to restore it. **Exit** cancels pending work and
closes the session. The queue lasts only for the current run.

From PowerShell in the `dist` directory, run

```powershell
./BloodTelegramDownloader.exe configure
./BloodTelegramDownloader.exe login
./BloodTelegramDownloader.exe download 'https://t.me/public_channel/42' "$HOME/Videos"
./BloodTelegramDownloader.exe download 'https://t.me/c/9000000001/7/42?single' "$HOME/Videos" --overwrite
```

On Linux use `./BloodTelegramDownloader` with the same arguments.
The command line runs one download, writes progress to stderr, and prints
the absolute saved path to stdout. Press **Ctrl+C** to cancel.

- Names come from the file or caption. For example, `Show 1x2.mkv` becomes
  `Show.S01E02.mkv`. English and Hebrew episode labels, multiple episodes and
  ranges are supported. Ambiguous names are kept conservative. Unsafe path
  characters are removed or replaced. Basenames are capped at 180 UTF-8 bytes.
- Collisions get a suffix such as ` (2)`. **Replace** or `--overwrite` opts
  into replacing the base name. The original survives a failed transfer.
- TDLib caches the media locally. The app copies it into a temporary sibling,
  verifies the byte count, flushes, then publishes it atomically. Allow space
  for both copies. The app asks TDLib to delete cached media when finished.
  Cache files can remain after an interruption.

| Exit code | Meaning |
|---|---|
| 0 | Success |
| 1 | Runtime or dependency error |
| 2 | Invalid arguments or link |
| 3 | Account configuration or sign-in needed |
| 4 | Missing, inaccessible, unsavable or non-video post |
| 5 | Storage, destination or file integrity error |
| 6 | Telegram wait, timeout or network error |
| 7 | Account in use |
| 130 | Cancelled |

## Account privacy

Windows uses a private directory under `%LOCALAPPDATA%\BloodTelegramDownloader`
and protects the profile with user-scoped DPAPI. Linux uses
`$XDG_DATA_HOME/BloodTelegramDownloader` or `~/.local/share/BloodTelegramDownloader`
with directory mode 0700 and a **plaintext** profile restricted to mode 0600.
The profile contains the API credentials, phone and a random TDLib database
key. Treat the whole directory as sensitive. Keep saved videos outside it.

`logout` or **Forget local account** removes the local profile and TDLib
data, including the media cache. To revoke access on Telegram's servers,
use **Settings → Devices** in Telegram. No session files, verification codes
or real account credentials belong in bug reports or test data.

## Development

Blood owns the CLI, link parsing, authorization flow, TDLib requests and
response validation, naming, queue and download state machine. Files in
`native/` adapt the TDLib C API, OS file operations, terminal and Win32 UI.
The project uses no external Blood packages.

```sh
blood check
blood lint
blood test
# After building dist on Linux
python3 tests/integration.py
clang -std=c11 -pthread tests/platform_test.c native/platform.c -o dist/platform_test
./dist/platform_test
```

The Windows CI job also builds and runs `tests/window_test.c` against the
Win32 adapter to check selection, progress, cancellation, retry and exit.

Tests use synthetic posts, a temporary profile, and a test-only TDLib
replacement. They require no Telegram credentials. For a live smoke test,
sign in locally, save a video you own, and compare its bytes to the original.
Try cancelling an overwrite and confirm the previous file is unchanged.

## License

[MIT](LICENSE). Based on the original project by rantri and contributors.
The scripts obtain [prebuilt TDLib](https://github.com/eilvelia/tdl/tree/main/packages/prebuilt-tdlib)
from npm, built from [tdlib/td](https://github.com/tdlib/td/tree/61f2c63ee8aa0020f00d1d937b3eefb47a466767).
See [licenses](licenses) for upstream notices. This is an independent
client and is not affiliated with Telegram.
