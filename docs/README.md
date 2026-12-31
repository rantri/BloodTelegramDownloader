# BloodTelegramDownloader documentation

**[Save your first video](getting-started.md)** walks through installation,
sign-in and a first download on Windows or Linux. If you already use the
[original C# app](migration-from-csharp.md), start with the differences in
accounts, saved files and queue behavior.

## Set up the app

1. [Installation](installation.md) — Check system requirements, build from source or use a portable package, then verify TDLib.
2. [Telegram setup](telegram-setup.md) — Get API credentials, sign in, complete two-step verification and change accounts.
3. [Account security](security.md) — Find the profile and cache, protect them and revoke access.

## Save and manage videos

| I want to… | Guide |
| --- | --- |
| Add several jobs, cancel one or restore the tray window | [Windows desktop guide](gui-guide.md) |
| Run a single download or capture the saved path in a script | [CLI reference and exit codes](cli-reference.md) |
| Save a private post, a topic message or one video from an album | [Downloads and supported links](downloading.md) |
| Predict an episode name or avoid replacing an existing video | [File naming](file-naming.md) |
| Fix an error, a Telegram wait or a stalled download | [Troubleshooting](troubleshooting.md) |

## Work on the code

1. [Migration from C#](migration-from-csharp.md) compares the original project and this port.
2. [Architecture](architecture.md) traces a post through the queue, TDLib and the final file copy.
3. [Blood development](blood-development.md) explains the toolchain, ownership, effects and native interfaces.
4. [Testing](testing.md) covers unit tests, simulated Telegram replies and manual checks.
5. [Build and release](build-and-release.md) explains dependency checks, CI and packaging for each platform.
6. [Roadmap](roadmap.md) separates current behavior, test coverage and proposed improvements.

[Back to the project](../README.md)
