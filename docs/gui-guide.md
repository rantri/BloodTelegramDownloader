# Windows desktop guide

[Documentation](README.md)

Open `BloodTelegramDownloader.exe` on Windows x64 or run
`./BloodTelegramDownloader.exe gui` from the app folder. On Linux, use
the [command line](cli-reference.md).

![Windows start screen with account controls, link and folder fields, and an empty queue](assets/windows-start.png)

*Both screenshots show the app's Win32 controls running under Wine. The
queue uses sample links, filenames and progress values.*

## Set up the account

Choose **Set up account**, then **Sign in**. Enter credentials only in the
local prompts. The [Telegram setup guide](telegram-setup.md) covers API
registration, codes and two-step verification. The Windows desktop and
CLI use the same profile. Account buttons are unavailable while the queue
is active.

## Add a video

1. Paste a [direct message link](downloading.md) into **Telegram post link**.
2. Enter an existing **Destination folder** or select **Browse...**.
3. Leave **Replace an existing file after the download succeeds** unchecked
   to keep both copies if a [filename](file-naming.md) already exists.
   Check it only if you want to replace the file with the generated name.
4. Choose **Add download** or press **Enter** in either text field.
   Repeat with another link to add more rows.

Each row keeps the link, folder and replacement choice from the moment you
added it. Editing the fields affects the next job.

## Read the queue

![Five video jobs with one completed, three downloading, and one queued. Selecting the second row shows its link and path below the list.](assets/windows-queue.png)

In this example, `Lake.S01E02.mp4` is 75% downloaded. Select its row to see
the full link, destination and status in the lower panel. The last row is
waiting because three jobs are already active. The oldest waiting job starts
when a slot opens.

| Status | What's happening |
| --- | --- |
| Queued | The app is opening the session or waiting for an available slot. |
| Resolving | Telegram is looking up the message. The app checks the video and chooses its name. |
| Finding private channel | The app checks your main and archived chat lists as needed, then retries the [private link](downloading.md#check-whether-the-post-can-be-saved) once. |
| Downloading | The percentage and byte counts show the transfer to the local cache. |
| Saving | The app copies one video at a time into the destination. Other completed transfers wait here, even at 100%. |
| Complete | The file is ready. Select the row for the final path, including any collision number. |
| Cancelling | A local copy is stopping. Wait for the final status. |
| Cancelled or Failed | Select the row to see details and decide whether to retry. |

## Cancel or retry

**Cancel selected** stops the selected job. Other rows continue, including
any that need the same Telegram file. If the final rename has already
succeeded, the row can still finish as **Complete**.

**Retry selected** adds a new row for a failed or cancelled job. It reuses
the original link, folder and replacement choice. The original row remains
visible. To change any setting, use **Add download** with the new values.
For repeated failures, check [Troubleshooting](troubleshooting.md).

## Close, hide or exit

- **Close (×) with active jobs** hides the window in the notification area.
  Double-click the tray icon or right-click it and choose **Show**. If Windows
  cannot add the icon, the app minimizes instead.
- **Close (×) while idle** exits the app.
- **Exit** in the window or tray menu cancels pending work and closes the
  app. The queue lasts only for this run. Saved videos and the local sign-in
  remain available.

To clear the saved profile and cache, wait for the queue to become idle,
choose **Forget local account** and confirm. Follow the [account removal
steps](security.md#remove-access) to revoke the session in Telegram as well.
