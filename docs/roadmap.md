# Roadmap

[Documentation](README.md)

## Current behavior in the v0.1.1 prerelease

| Area | Available now | Current limit |
| --- | --- | --- |
| [Downloads](downloading.md) | Direct public, private and topic links, including an individual album item | One video per link. Your account needs access. Telegram may refuse a file request. |
| [Windows desktop](gui-guide.md) | Three active jobs, cancellation, retry and tray controls | The queue lasts for one run. Retry creates a new job and cannot resume a partial destination file. |
| [CLI](cli-reference.md) | One download per invocation on Windows and Linux x86-64 | One process can use the account at a time. Linux has no desktop window. |
| [Files](file-naming.md) | English and Hebrew episode naming, collision numbering and optional replacement | TDLib caches the media first, so the final copy needs additional disk space. |
| [Accounts](security.md) | One local profile per OS user with a separate Telegram session | On Linux the owner-only profile contains credentials in plaintext. |
| [Distribution](build-and-release.md) | GitHub Actions builds and tests each version tag, then publishes a prerelease with [portable packages](installation.md#use-a-portable-package) and SHA-256 checksums | The prerelease targets Windows x64 and Linux x86-64 with glibc. |

## What has been checked

The [CI run for the initial port](https://github.com/rantri/BloodTelegramDownloader/actions/runs/52910564749)
passed on Linux and Windows. It exercised the Blood tests, native builds,
real TDLib version checks, Linux CLI and file operations, and Windows
controls.

The v0.1.1 [integration tests](testing.md#linux-integration-tests) use
simulated Telegram replies for private chat lookups, file requests with
`can_be_saved` set to false, refused transfers, rate limits and cancellation.

Real-account sign-in, live transfers and tray behavior on a user's desktop
need [manual verification](testing.md#optional-manual-checks). The screenshots
in the Windows guide illustrate the interface using sample jobs.

## Proposed improvements

These ideas have no scheduled release. Each includes a way to check the result.

| Proposal | How to verify it |
| --- | --- |
| Show a retry time when Telegram supplies a flood-wait duration | Simulate a wait with a known duration and check that the user sees when to retry. |
| Offer opt-in queue recovery on Windows | Restart with pending jobs, review them before resubmission and verify that clearing the account removes saved links. |
| Add Linux desktop keyring support | Check sign-in with the keyring unlocked, locked and unavailable. Make the storage choice visible before saving credentials. |

For differences from the original application, see [Migration from C#](migration-from-csharp.md).
