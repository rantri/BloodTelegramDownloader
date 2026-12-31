# Testing

[Documentation](README.md)

The automated tests use synthetic data and need no Telegram account. Run
commands from the repository root after [setting up Blood](installation.md).
The [CI workflow](../.github/workflows/ci.yml) runs the shared checks on
Linux and Windows, then exercises each platform's native code.

## Shared checks

```sh
blood check
blood lint
blood test
```

Use `blood test links_tests.blood` to focus on a file or
`blood test -k 'reserve names'` to select a test by title. Run the full
suite before submitting a change.

| Test file | What it checks |
| --- | --- |
| [links_tests.blood](../links_tests.blood) | Direct, private and topic URLs, unsupported hosts, queries and numeric bounds |
| [media_tests.blood](../media_tests.blood) | Exact message ID, media restrictions, video metadata, completion, account validation and JSON encoding |
| [names_tests.blood](../names_tests.blood) | Episode patterns, Unicode, ambiguous names and generated hostile inputs |
| [queue_tests.blood](../queue_tests.blood) | Three active jobs, FIFO order, retry, path conflicts and progress for shared files |

## Linux integration tests

[Build the app](build-and-release.md) first. Use Python 3 with its standard
library and a C compiler. Rebuild after edits because the CLI test copies
the executable from `dist/`.

```sh
python3 tests/integration.py
mkdir -p build
"${BLOOD_CC:-clang}" -std=c11 -Wall -Wextra -Werror -pthread tests/platform_test.c native/platform.c -o build/platform_test
./build/platform_test
```

[The Python test](../tests/integration.py) puts the executable in a temporary
directory beside a library compiled from [fake_td.c](../tests/fake_td.c).
The test isolates `HOME` and `XDG_DATA_HOME`. It uses a pseudoterminal to
check masked sign-in, then exercises account locking, downloads, collisions,
failed replacements, cancellation and local logout.

To reproduce a bad Telegram reply, change one field in a synthetic
`message()` result. Pass the result as `reply` to `run` with the expected
[exit code](cli-reference.md). Inspect the request trace to distinguish a
rejected post from a refused transfer. Temporary media should never reach
`downloadFile`. A regular video with `can_be_saved` set to false should
reach it. For an unknown private chat, check the `getChats` requests and
the single repeated lookup. The fake sends `SIGINT` during `downloadFile`
for the cancellation case.

[The C test](../tests/platform_test.c) checks directory permissions, locking
across processes, symlink handling, exact byte counts and cancellation
during a local copy. Both programs print a success message and exit zero.

## Windows control test

Use x64 Developer PowerShell with Clang on `PATH`. The test opens a real
window briefly and runs without TDLib.

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
New-Item -ItemType Directory -Path build -Force | Out-Null
clang.exe -std=c11 tests/window_test.c -o build/window_test.exe -luser32 -lgdi32 -lcomctl32 -lshell32 -lole32 -luuid
./build/window_test.exe
```

[window_test.c](../tests/window_test.c) includes the Win32 adapter directly.
It drives controls with synthetic rows and checks selection, progress,
cancel and retry actions, account buttons and idle close.

## Optional manual checks

1. Run `doctor` on the [packaged build](build-and-release.md) to check
   that the real TDLib library loads.
2. [Sign in locally](telegram-setup.md) and save a video you own into an
   empty directory. For a video posted unchanged as a file, compare its
   SHA-256 with the original. Verify the CLI prints only the final path
   on stdout.
3. Repeat the download and check the numbered name. Cancel an overwrite
   before publication and confirm the original bytes remain intact.
4. In the [Windows app](gui-guide.md), queue four large videos. Check
   that the fourth waits, cancel one active row, then retry it. Close the
   busy window and restore it from the tray.

Report the OS, application version, failing step and sanitized error.
Keep real messages, account data and media out of test fixtures and logs.
