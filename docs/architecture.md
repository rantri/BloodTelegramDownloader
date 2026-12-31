# Architecture

[Documentation](README.md)

A CLI download and a Windows queue entry follow the same path. Blood owns
the jobs and interprets Telegram responses. TDLib handles the network and
cache. A C worker copies finished videos into the chosen folder.

```mermaid
flowchart TD
    CLI[Command line] --> Main[Blood event loop]
    Win[Win32 window and tray] <--> Main
    Main --> Account[Account and sign-in]
    Main --> Queue[Download queue]
    Queue --> Rules[Link, media and naming rules]
    Account --> Native[Native service]
    Queue --> Native
    Native --> TD[TDLib JSON client]
    Native --> OS[Profile lock and file operations]
    TD --> Cache[(Local cache)]
    Cache --> Worker[Copy worker]
    OS --> Worker
    Worker --> Folder[(Destination)]
```

## Where to make a change

| Responsibility | Source |
| --- | --- |
| Dispatch commands, accept UI actions, poll events and enforce timeouts | [main.blood](../main.blood) |
| Configure the profile, handle login challenges and classify Telegram errors | [account.blood](../account.blood) |
| Validate links, check returned media and construct safe filenames | [links.blood](../links.blood), [media.blood](../media.blood), [names.blood](../names.blood) |
| Schedule jobs, route replies, reserve paths and coordinate the copy worker | [queue.blood](../queue.blood) |
| Bind Blood to the OS and TDLib | [native.blood](../native.blood), [platform.c](../native/platform.c), [td.c](../native/td.c) |
| Display controls, dialogs and tray actions on Windows, supply stubs on Linux | [window.c](../native/window.c), [headless.c](../native/headless.c) |

## Connect Blood to TDLib

The [C adapter](../native/td.c) loads the library beside the executable,
resolves the TDLib JSON functions and disables TDLib logging before
creating the client. Blood sends JSON requests and polls for replies through
the [Native service](../native.blood). The client uses the profile's
database key and stores session data and cached files in `td/`.

During `login`, [account.blood](../account.blood) responds to authorization
updates with the saved phone number and prompts for codes or a password
when required. During a download, a request for interactive sign-in ends
the batch with code `3`. This keeps a script from waiting for a prompt.

## Follow one download

`enqueue` validates the link and resolves the destination to an existing
absolute directory. When the first job arrives, `run_queue` locks the
[local account](security.md) and opens one TDLib client for the whole
batch. The sequence below assumes a valid [saved session](telegram-setup.md).

```mermaid
sequenceDiagram
    participant App as Blood event loop
    participant TD as TDLib
    participant Disk as Copy worker
    App->>TD: setTdlibParameters
    TD-->>App: authorizationStateReady
    App->>TD: getMessageLinkInfo
    TD-->>App: messageLinkInfo
    opt Missing message and unknown private chat
        App->>TD: getChats for main list
        TD-->>App: Chat IDs
        opt Target absent from main list
            App->>TD: getChats for archive
            TD-->>App: Chat IDs
        end
        App->>TD: getMessageLinkInfo for the same link
        TD-->>App: messageLinkInfo
    end
    App->>App: Validate message and reserve name
    App->>TD: downloadFile
    TD-->>App: updateFile progress
    TD-->>App: file with complete local path
    App->>Disk: Copy to temporary sibling
    Disk->>Disk: Check size, flush and rename
    Disk-->>App: Report result
    App->>TD: deleteFile after last use
```

The canonical URL ends in `?single`. For message 42, the server ID must
equal `42 × 2²⁰`. For a private link, the TDLib chat ID is
`−1,000,000,000,000 − channel ID`. If the message is missing and TDLib
does not know the chat, the app requests up to 1,000 chats from
`chatListMain` with `getChats`, then up to 1,000 from `chatListArchive` if
needed. It retries `getMessageLinkInfo` once.

Blood checks the exact message ID and, for private links, the returned chat
ID. It validates the media type, file ID and size and excludes temporary
and secret media. For an ordinary video, it sends
`downloadFile` even when `can_be_saved` is false. A refusal stops the job
with code `4`. The request uses `synchronous: true` to defer the final
reply until the transfer finishes. Sending the request still returns
immediately, so the event loop can process progress and cancellation.

## Queue lifecycle

Jobs move through `Queued → Resolving → Downloading → Staged → Saving →
Ended`. The desktop starts queued jobs in arrival order with at most three
active. Only one worker saves at a time. The CLI creates one job.

- **Identity.** Each row keeps its one-based ID. TDLib returns that ID in
  `@extra`. A retry creates a fresh row, so late replies cannot complete it.
- **Shared files.** Progress follows the TDLib file ID. Cancelling a row
  leaves the transfer running if another active job uses the same file.
- **Publication.** A collision during a normal save sends the job back to
  `Staged` with a [numbered name](file-naming.md). Cancelling a save enters
  `Cancelling` until the worker finishes. A successful rename wins the race.
- **Cleanup.** After the last user of a file finishes, the app requests
  cache deletion. When the queue drains, Blood destroys the client before
  releasing the lock. Rows live only for the current process.

See [testing](testing.md) for ways to exercise those transitions offline.
