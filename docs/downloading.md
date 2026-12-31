# Download a video from a Telegram post

[Documentation](README.md)

After [signing in](telegram-setup.md), open a video you have permission to save
in Telegram. Copy the link to **that video message**. In an album, each item
has its own message ID. One link saves one original video without conversion.

## Choose a link

These examples illustrate the accepted formats. Substitute a post your
signed-in account can open.

| Post | Link format | Example |
| --- | --- | --- |
| Public | `https://t.me/<username>/<message>` | `https://t.me/public_channel/42` |
| Public topic | `https://t.me/<username>/<topic>/<message>` | `https://telegram.me/public_channel/7/42?t=10` |
| Private | `https://t.me/c/<channel>/<message>` | `https://t.me/c/9000000001/42` |
| Private topic | `https://t.me/c/<channel>/<topic>/<message>` | `https://t.me/c/9000000001/7/42?single` |

The final number always selects the message. For example, the private topic
link above resolves to `https://t.me/c/9000000001/42?single`. The app drops the
topic and playback timestamp, requests a single item and checks that Telegram
returned message 42. A timestamp does not trim the video.

- Use HTTPS on `t.me` or `telegram.me`, with the default port or explicit
  `:443`. Only the query keys `single` and `t` are accepted.
- Public usernames must start with an ASCII letter and contain 3–32 ASCII
  letters, digits or underscores. The parser reserves `joinchat`, `addstickers`,
  `addemoji`, `share`, `proxy` and `socks`.
- Message and topic IDs must be positive decimal integers up to 2,147,483,647.
  The private channel ID after `/c/` must be positive and at most
  9,223,372,036,854,775,807. Use the digits from the link without a `-100` prefix.
- Invitation links, comments such as `?comment=23`, fragments, embedded
  credentials, extra path segments and trailing slashes fail validation.
  The input limit is 4,096 UTF-8 bytes.

See the [link parser](../links.blood) and [accepted and rejected examples](../links_tests.blood).

## Choose a destination

Use an existing, writable folder outside the app's account directory. The app
[chooses the filename](file-naming.md). A missing folder or a path to a file
fails before the app connects to Telegram.

- In the [Windows app](gui-guide.md), paste the link, choose the folder
  and select **Add download**. Up to three jobs run together.
- The [command line](cli-reference.md) handles one link per invocation.
  To try it in PowerShell, open the Windows `dist` directory and run

  ```powershell
  ./BloodTelegramDownloader.exe download 'https://t.me/public_channel/42' "$HOME/Videos"
  ```

  On Linux use `./BloodTelegramDownloader` with the same arguments. Quote
  links so the shell preserves characters such as `&`. On success, standard
  output contains the absolute path. Progress and errors go to standard error.

## Check whether the post can be saved

Private posts require access through your signed-in account. **Viewing a post
does not guarantee permission to save it.** If Telegram's TDLib reports
`can_be_saved` as false or omits it, the app stops before requesting the file.
The CLI returns code `4`. This also covers a missing or mismatched message,
unsupported media and a file with no known positive size.

The [media checks](../media.blood) accept Telegram video messages, plus
documents and animations with a MIME type beginning with `video/`. A filename
ending in `.mp4` alone cannot qualify a document. The [integration test](../tests/integration.py)
checks that a protected post triggers only a lookup.

## Wait for the save to finish

Allow space for the TDLib cache and a second copy in the destination. For a
2 GB video on one drive, budget roughly 4 GB of free space. After the transfer
reaches 100%, the job can still show **Saving**. The app checks the file ID and
size, copies the bytes to a temporary `.partial` file, flushes it and renames it
into place. Wait for **Complete** or the CLI's final path.

To cancel, press **Ctrl+C** or choose **Cancel selected**. A cancellation before
the final rename preserves an existing file. Once the rename succeeds, the save
is complete. The app requests cache cleanup after the last job using the file
finishes. An interruption can leave cached or temporary files behind.
See [troubleshooting](troubleshooting.md) for failed downloads and Telegram waits.
