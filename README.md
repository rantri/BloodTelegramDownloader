# BloodTelegramDownloader

Save the original video from a Telegram post to a folder you choose. Use the
**Windows desktop app** to queue up to three active downloads or the **Windows
and Linux CLI** to save one post at a time.

[First download](docs/getting-started.md) · [Windows guide](docs/gui-guide.md) · [CLI reference](docs/cli-reference.md) · [All documentation](docs/README.md)

## Download the v0.1.0 prerelease

| Platform | Portable package |
| --- | --- |
| Windows 10 or 11 x64 | [Windows ZIP](https://github.com/rantri/BloodTelegramDownloader/releases/download/v0.1.0/BloodTelegramDownloader-0.1.0-windows-x64.zip) |
| Linux x86-64 with glibc | [Linux tar.gz](https://github.com/rantri/BloodTelegramDownloader/releases/download/v0.1.0/BloodTelegramDownloader-0.1.0-linux-x86_64.tar.gz) |

Download [SHA256SUMS.txt](https://github.com/rantri/BloodTelegramDownloader/releases/download/v0.1.0/SHA256SUMS.txt)
alongside your package. Follow the [installation guide](docs/installation.md#use-a-portable-package)
to verify it, extract it and check TDLib. Keep the executable and library together.

[Release notes](https://github.com/rantri/BloodTelegramDownloader/releases/tag/v0.1.0) · [Build from source](docs/installation.md#build-from-source)

## Save a video

1. Get your own API ID and hash at [my.telegram.org/apps](https://my.telegram.org/apps).
   Choose **Set up account** and **Sign in**, or run `configure` and `login`.
   Enter credentials only at the [local prompts](docs/telegram-setup.md).
2. Copy a [direct post link](docs/downloading.md) to a video you have
   permission to save. In the Windows app, paste it, choose an existing
   folder and select **Add download**.
3. Wait for **Complete** or the final path on the command line. The app
   [numbers duplicate filenames](docs/file-naming.md) by default.

On Linux, run this command from the app folder after signing in. Substitute
your own post link and an existing directory.

```sh
./BloodTelegramDownloader download 'https://t.me/public_channel/42' "$HOME/Videos"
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
