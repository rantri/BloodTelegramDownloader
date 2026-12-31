# Command-line reference

[Documentation](README.md)

Run from `dist/` or the extracted application folder. Use
`./BloodTelegramDownloader.exe` in Windows PowerShell and
`./BloodTelegramDownloader` in a Linux shell. The table lists platform differences.

## Commands

| Arguments after the executable | Result |
| --- | --- |
| No arguments | Open the [desktop window](gui-guide.md) on Windows. Print help on Linux. |
| `help`, `-h`, `--help` | Print usage and exit. |
| `version`, `--version` | Print the app name and version. |
| `doctor` | Load the adjacent TDLib library and print its version. Works offline without a profile. |
| `gui` | Open the Windows desktop window. Returns `1` on Linux. |
| `configure` | Prompt for your API ID, API hash and phone number. Refuses to replace a configured profile. |
| `login` | Use the saved profile and complete Telegram's sign-in challenges. |
| `download <post-link> <existing-folder> [--overwrite]` | Save the linked video, print its absolute path and exit. |
| `logout` | Immediately delete the local profile, TDLib session and cache. Revoke server access separately in [Telegram Devices](security.md#remove-access). |

Command names ignore ASCII case. Only `download` takes additional arguments.
Run `configure` and `login` in an interactive terminal. Enter sensitive
values at the prompts. See [Telegram setup](telegram-setup.md).

## Download arguments

1. **`<post-link>`** is a [direct HTTPS link](downloading.md#choose-a-link)
   to a specific message your account can access. The CLI accepts
   one link per invocation.
2. **`<existing-folder>`** is a writable directory. Relative paths start
   in your current working directory. The app [chooses the filename](file-naming.md).
3. **`--overwrite`** is optional. Spell it in lowercase and place it last.
   By default, collisions add ` (2)`, ` (3)` and so on. With replacement
   enabled, a successful save replaces the original base name.

Quote both arguments to preserve spaces and query characters. These examples
use illustrative links. Substitute a post you have permission to download
and an existing destination.

**Windows PowerShell** with the default collision behavior

```powershell
./BloodTelegramDownloader.exe download 'https://t.me/public_channel/42' "$HOME/Videos"
```

**Linux** with replacement enabled for one item in a private topic

```sh
./BloodTelegramDownloader download 'https://t.me/c/9000000001/7/42?single' "$HOME/Videos" --overwrite
```

Press **Ctrl+C** to cancel. A cancellation before the final rename preserves
any earlier file. Only one process can use the saved account at a time.
For parallel downloads use the [Windows queue](gui-guide.md).

## Use the saved path in a script

A successful download prints the absolute path and a newline to **stdout**.
Progress and errors go to **stderr**. For private links, **Finding private
channel** means the app is checking your [chat lists](downloading.md#check-whether-the-post-can-be-saved)
before it retries the lookup. Keep these streams separate and check
the exit code before using the path. Both examples assume `$HOME/Videos` already exists.
Avoid logging private links and filenames.

**PowerShell**

```powershell
$link = Read-Host 'Paste the Telegram post link'
$path = ./BloodTelegramDownloader.exe download "$link" "$HOME/Videos"
$code = $LASTEXITCODE
if ($code -ne 0) { throw "Download failed with exit code $code" }
Get-Item -LiteralPath $path
```

**Linux shell**

```sh
printf 'Paste the Telegram post link and press Enter\n'
IFS= read -r link
if path=$(./BloodTelegramDownloader download "$link" "$HOME/Videos")
then
  printf 'Saved %s\n' "$path"
else
  code=$?
  printf 'Download failed with exit code %s\n' "$code" >&2
fi
```

## Exit codes

| Code | Meaning | Next step |
| --- | --- | --- |
| `0` | Command succeeded | For a download, use the printed path. |
| `1` | Runtime, dependency or output failure, or `gui` on Linux | Check the platform, run `doctor` and verify the output stream. |
| `2` | Invalid command, arguments, link or setup input | Check the argument order, link and account fields. |
| `3` | Profile or sign-in needed, rejected or already configured | Run `login` if configured. Otherwise run `configure` first. |
| `4` | Missing or mismatched message, unsupported or temporary media, invalid file metadata, or Telegram refusal | Read the [specific reason](troubleshooting.md#link-or-post-rejected) on stderr. |
| `5` | Storage, destination, conflicting replacement or file size error | Check folder access, free space and any competing job. |
| `6` | Telegram rate limit, timeout or service error | Check connectivity and wait before retrying. |
| `7` | Another operation holds the account lock | Wait for it to finish. Check the Windows tray. |
| `130` | Cancelled or interactive input unavailable | Retry in a terminal when ready. |

See [Troubleshooting](troubleshooting.md) for recovery steps. The command
parser lives in [main.blood](../main.blood), with Telegram error handling
in [account.blood](../account.blood).
