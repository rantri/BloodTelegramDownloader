# BloodTelegramDownloader

Save the original video from a Telegram post to a folder you choose. Use the
**Windows desktop app** to queue up to three active downloads or the **Windows
and Linux CLI** to save one post at a time.

[First download](docs/getting-started.md) · [Windows guide](docs/gui-guide.md) · [CLI reference](docs/cli-reference.md) · [All documentation](docs/README.md)

## Build and run

Follow the [installation guide](docs/installation.md) to install Blood 0.0.28,
Clang 16 or later and the platform tools. From the repository root, run the
commands for your system. The build fetches and verifies TDLib 1.8.73.

**Windows 10 or 11 x64** in Developer PowerShell 7.4+

```powershell
./scripts/build.ps1
./dist/BloodTelegramDownloader.exe doctor
./dist/BloodTelegramDownloader.exe gui
```

**Linux x86-64** with glibc

```sh
./scripts/build.sh
./dist/BloodTelegramDownloader doctor
./dist/BloodTelegramDownloader --help
```

Keep the executable, TDLib library and licenses in `dist/` together.
If `doctor` fails, see [Troubleshooting](docs/troubleshooting.md).

## Save a video

1. Get your own API ID and hash at [my.telegram.org/apps](https://my.telegram.org/apps).
   Choose **Set up account** and **Sign in**, or run `configure` and `login`.
   Enter credentials only at the [local prompts](docs/telegram-setup.md).
2. Copy a [direct post link](docs/downloading.md) to a video you have
   permission to save. In the Windows app, paste it, choose an existing
   folder and select **Add download**.
3. Wait for **Complete** or the final path on the command line. The app
   [numbers duplicate filenames](docs/file-naming.md) by default.

For example, after signing in on Linux, replace the example URL with your own
and choose an existing directory.

```sh
./dist/BloodTelegramDownloader download 'https://t.me/public_channel/42' "$HOME/Videos"
```

The app uses a separate Telegram session. Windows protects the profile with
DPAPI. Linux stores it in **plaintext** with owner-only permissions.
See [account security](docs/security.md) for storage locations and removal.

## Project

This [Blood](https://github.com/anomalyco/blood) port of
[rantri/TelegramDownloader](https://github.com/rantri/TelegramDownloader/tree/f3309a32c9335554f29a09576af2b7b9a07c5e3a)
is an independent client unaffiliated with Telegram.
Read the [C# migration guide](docs/migration-from-csharp.md),
[architecture](docs/architecture.md) and [tests](docs/testing.md).

[MIT license](LICENSE) · [Third-party notices](licenses/README.md) ·
[Prebuilt TDLib](https://github.com/eilvelia/tdl/tree/main/packages/prebuilt-tdlib) ·
[TDLib source](https://github.com/tdlib/td/tree/61f2c63ee8aa0020f00d1d937b3eefb47a466767)
