# Developing with Blood

[Documentation](README.md)

Follow [installation](installation.md) to set up **Blood 0.0.28** and
Clang. Run the commands below from the repository root. The compiler is
pre-alpha, so match the toolchain pinned in [package.blood](../package.blood).
The package uses Blood's standard library and local C adapters.

```sh
blood --version
blood check
blood lint
blood test
```

Blood synchronizes source edits into its local compiler cache when you run
these commands. Edit the `.blood` files directly. For a runnable application
with TDLib beside it, follow [build and release](build-and-release.md).

## Find your way around

The files share `namespace downloader`. The entry point is `downloader.main`
in [main.blood](../main.blood). Use the compiler to look up the actual
signatures on your machine.

```sh
blood guide
blood guide list
blood guide std
blood guide ownership
blood guide effects
blood guide ffi
blood show --sig downloader.parse_post downloader.video downloader.Job.retry
blood map --sig 'std.json.Cursor.*'
```

The upstream [Blood skill](https://github.com/anomalyco/blood/blob/v0.0.28/skills/blood/SKILL.md)
is a compact syntax reference. See [architecture](architecture.md) for the
roles of the individual files.

## Read a queue operation

This branch in [main.blood](../main.blood) handles a retry.

```blood
if jobs[i].retry() is .Some(copy) { jobs.push(move copy) }
```

- `Job.retry` borrows the selected job. Its `Option<Job>` result is
  `.None` for an active or successful row.
- [Job.new](../queue.blood) clones the post and folder so the new entry
  owns its data. `move copy` transfers that entry into the vector.
- `mut jobs` gives a function exclusive access to modify the vector. A
  view such as `jobs[i]` must stop being used before the vector grows.

## Effects and cleanup

A function declares the services it uses with `needs`. The entry point
supplies `std.sys.Host`, `Native` and `Window` with `provide`. Keep parsing
and [naming](file-naming.md) independent of those services so a test can
call the functions directly.

Fallible operations use `fails`. Use `?` to propagate a failure or `??`
to supply a fallback. For example, [media.blood](../media.blood) uses
`event.field("message") ?? return .None` to reject incomplete replies.
`defer` runs cleanup in reverse order on a normal return or propagated
failure. In `run_queue` this closes the client before unlocking the account.

## Changing the C interface

1. Declare a `btd_*` symbol in the appropriate `extern service` in
   [native.blood](../native.blood). Keep new C sources and platform libraries
   in the matching `Link` entry in [package.blood](../package.blood).
2. Match argument widths and lifetimes. A `mut out: [u8]` buffer passes a
   pointer and a `size_t` capacity. Return the UTF-8 byte count excluding
   the terminator. Create temporary `std.ffi.CStr` values inside
   `provide { std.mem.Arena }`. Copy data that C will use after the call,
   as `btd_begin_copy` does in [platform.c](../native/platform.c).
3. For window calls, keep the [Linux stubs](../native/headless.c) in sync
   with [Win32](../native/window.c). Run the relevant [tests](testing.md)
   and build both targets after interface changes.

Use `priv` for helpers and `pub` for shared operations. Follow the existing
`snake_case` function and `PascalCase` type names. Add a regression case
to the matching `*_tests.blood` file whenever behavior changes.
