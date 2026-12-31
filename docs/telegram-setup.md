# Set up your Telegram account

[Documentation](README.md)

Use an existing Telegram account that can open the posts you want to save.
BloodTelegramDownloader signs in independently of Telegram Desktop and the
[C# downloader](migration-from-csharp.md). On Windows the [desktop window](gui-guide.md)
and [command line](cli-reference.md) share one saved account for your Windows user.

## Get an API ID and hash

1. Sign in at [my.telegram.org/apps](https://my.telegram.org/apps) with your Telegram phone number.
2. Open **API development tools**. If you already registered an application, open its details.
   Otherwise, complete the application form and choose **Create application**.
3. Find **App api_id** and **App api_hash**. Keep the page private. You will enter both
   values directly in the downloader.

Telegram explains registration in [Obtaining api_id](https://core.telegram.org/api/obtaining_api_id).
A bot token cannot sign in to this app.

## Configure the downloader

Choose **Set up account** in the Windows app, or run the command for your
platform in an interactive terminal inside `dist` or the extracted app folder.

| Terminal | Command |
| --- | --- |
| Windows PowerShell | `./BloodTelegramDownloader.exe configure` |
| Linux shell | `./BloodTelegramDownloader configure` |

Enter the following values in order. Press **Enter** or click **Continue** after each one.

| Prompt | What to enter |
| --- | --- |
| API ID | The number from your application details, between 1 and 2,147,483,647. |
| API hash | All 32 hexadecimal digits, without spaces or quotation marks. |
| Phone number | A plus sign followed by the country code and number, 7–15 digits total. Omit spaces, punctuation and any leading zero after the plus sign. |

Only the API ID is visible as you type. A masked terminal prompt may appear blank.
The app saves your settings when it displays **Account configured. Sign in with login.**

## Sign in

Choose **Sign in** or run the corresponding command.

| Terminal | Command |
| --- | --- |
| Windows PowerShell | `./BloodTelegramDownloader.exe login` |
| Linux shell | `./BloodTelegramDownloader login` |

Telegram decides which checks are needed. Enter only what the current prompt requests.

- **Telegram verification code** — Check Telegram on a device where you are already
  signed in. Use the code for this sign-in attempt.
- **Email address** or **Email verification code** — Enter the requested address or
  the code Telegram sent to it.
- **Two-step verification password** — Enter the password you set up in Telegram.
  If you forgot it, use Telegram's own account recovery options.

Wait for **Signed in.** You can now [save a video](downloading.md).
Subsequent downloads reuse the session. If you cancel or a code expires, try
**Sign in** or `login` again with the saved settings.

## Change accounts or reset the local session

If the app reports that an account is already configured, try signing in first.
To change the phone number or API details, or recover from a damaged local
session, wait for the queue to finish and choose **Forget local account**.
Confirm the Windows dialog. The terminal command performs the removal immediately.

| Terminal | Command |
| --- | --- |
| Windows PowerShell | `./BloodTelegramDownloader.exe logout` |
| Linux shell | `./BloodTelegramDownloader logout` |

This deletes the local profile, session and media cache. Videos saved outside
the [account directory](security.md) stay in place. To revoke the session on
Telegram's servers, open **Settings → Devices** in Telegram and terminate the
matching session. To start fresh, configure the account and sign in again.

For missing codes, connection delays or account locks, see [Troubleshooting](troubleshooting.md).
