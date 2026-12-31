# How video filenames are chosen

[Documentation](README.md)

Choose a folder for the [download](downloading.md). The app derives a filename
from the linked video and its caption. If a script needs the exact path, read
the [CLI's standard output](cli-reference.md) after a successful download.

## Which title wins?

1. A clear season and episode in the original filename take priority. The app
   formats the title with dots and keeps release details from that name.
   An incomplete or conflicting episode marker keeps its original wording
   after cleanup.
2. A clear episode in the caption can supply a title, season and episode, even
   when the original has a useful ordinary name. The title can appear on the
   line immediately above the episode. The app considers up to 20 nonempty
   lines, skipping lines that start with `http://`, `https://` or `@`.
3. Otherwise, the app keeps a useful original name, then tries a caption
   title. Generic names such as `video_42` and `document123` give way to a
   title. The last fallback is `video-<message-id>` plus the extension.

## English and Hebrew examples

These examples come from the [filename tests](../names_tests.blood).

| Original name | Caption or other metadata | Saved name |
| --- | --- | --- |
| `Example Show 1x2 1080p WEB-DL.mkv` | — | `Example.Show.S01E02.1080p.WEB-DL.mkv` |
| `file_42.mkv` | Example Show Season 1 Episode 2 | `Example.Show.S01E02.mkv` |
| `video_42.mp4` | דוגמה עונה 1 פרק 11 | `דוגמה.S01E11.mp4` |
| `Show.S01E11.mp4` | Other Season2 Episode3 | `Show.S01E11.mp4` |
| `Show.S1E1E4.mp4` | — | `Show.S01E01E04.mp4` |
| `video.mp4` | Example Show S01E01–03 | `Example.Show.S01E01-E03.mp4` |
| `Show.S01.mp4` | Other Season 1 Episode 2 | `Show.S01.mp4` |
| `clip.mp4` | Episode 11 | `clip.mp4` |
| `recording.exe` | MIME type `video/mp4` | `recording.mp4` |
| No name | Message 42 with MIME type `video/webm` | `video-42.webm` |

## Safe filenames

The [naming code](../names.blood) reads up to 4,096 UTF-8 bytes each from
the original name and caption. It discards directory components from Windows
and Unix paths, normalizes Unicode to NFC, removes control and
directional formatting characters, replaces unsafe filename characters with
underscores and trims trailing spaces and periods. Reserved Windows names get
an underscore prefix, so `CON.mp4` becomes `_CON.mp4`.

A recognized video extension takes precedence and keeps its spelling. For
example, `clip.WEBM` stays unchanged even if the MIME type is `video/mp4`.
Otherwise the app uses a known MIME type or falls back to `.bin`. The extension
does not change the video bytes. The generated name, including its extension,
is limited to **180 UTF-8 bytes** before collision numbering. A long title
using multibyte characters can therefore fit fewer than 180 characters.

## When the name already exists

The default keeps both videos. If `Show.S01E02.mkv` is taken, the next
candidate is `Show.S01E02 (2).mkv`, then `Show.S01E02 (3).mkv`. Active
[queue jobs](../queue.blood) also reserve names. Check the final path because
another file can appear while the transfer runs.

Use `--overwrite` or the [Windows replacement option](gui-guide.md) only when
you want to replace the automatically chosen base name. A second job trying
to replace an already reserved path fails. The [save operation](../native/platform.c)
keeps the previous file in place until the verified copy is ready to rename.
