# Save your first video

[Documentation](README.md)

Start with a short video you own or have permission to download. Open the
post in Telegram with the account you plan to use, then choose **Copy Link**
on that message. If the post is an album, copy the link to the video you want.
One link saves one item.

## 1. Get the app

[Download and verify the v0.1.0 prerelease](installation.md#use-a-portable-package)
or [build from source](installation.md#build-from-source). Open the extracted
app folder or the local build's `dist/` folder. Check that `doctor` prints
`TDLib 1.8.73 ready`.

Get your API ID and hash from [my.telegram.org/apps](https://my.telegram.org/apps).
Keep a signed-in Telegram device nearby for verification. The downloader
creates its own session. See [Telegram setup](telegram-setup.md) if you
need to register an application or complete an email or password challenge.

## 2. Sign in and save

Choose one of the following routes. Use an existing folder outside the
[account directory](security.md). Leave room for both the cached video and
the saved copy.

### Windows desktop

1. Open `BloodTelegramDownloader.exe`. Select **Set up account** and enter
   your API ID, API hash and phone number with its country code.
2. Select **Sign in** and follow Telegram's prompts. Wait for **Signed in.**
3. Paste your link into **Telegram post link**. Choose **Browse...** and
   select the destination. Leave the replacement box unchecked.
4. Select **Add download**. When the row says **Complete**, select it
   to see the full path in the details below the queue.

The [Windows guide](gui-guide.md) shows the controls and a populated queue.

### Command line

Run each command in an interactive terminal. On first use, `configure`
prompts for your API ID, hash and phone number. Complete `login` before
running the download. On later runs, skip those first two commands.

**Windows PowerShell**

```powershell
./BloodTelegramDownloader.exe configure
./BloodTelegramDownloader.exe login
$folder = Join-Path $HOME 'Videos/Telegram'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$link = Read-Host 'Paste the Telegram post link'
./BloodTelegramDownloader.exe download "$link" "$folder"
```

**Linux shell**

```sh
./BloodTelegramDownloader configure
./BloodTelegramDownloader login
folder="$HOME/Videos/Telegram"
mkdir -p "$folder"
printf 'Paste the Telegram post link and press Enter\n'
IFS= read -r link
./BloodTelegramDownloader download "$link" "$folder"
```

## 3. Check the result

Open the path shown by the completed row or printed by the command.
A transfer can reach 100% while the app is still saving. Wait for the final
path before opening the file.

If you repeat the download, the app keeps both copies by default. For example,
`Lake.S01E02.mp4` becomes `Lake.S01E02 (2).mp4` on the second save.
See [File naming](file-naming.md) for more examples.

If the first attempt fails, check the [supported link formats](downloading.md),
look up the [exit code](cli-reference.md#exit-codes) or follow the
[troubleshooting guide](troubleshooting.md).
