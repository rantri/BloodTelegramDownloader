# Build and release

[Documentation](README.md)

Set up [Blood 0.0.28 and the native tools](installation.md) first. Run
the commands from the repository root on the target operating system.
Both scripts need network access to download the TDLib archive.

## Build and check

**Linux x86-64 with glibc** uses [build.sh](../scripts/build.sh).

```sh
./scripts/build.sh
./dist/BloodTelegramDownloader --version
./dist/BloodTelegramDownloader doctor
```

**Windows x64** uses [build.ps1](../scripts/build.ps1) in Developer
PowerShell 7.4 or newer.

```powershell
./scripts/build.ps1
./dist/BloodTelegramDownloader.exe --version
./dist/BloodTelegramDownloader.exe doctor
```

The scripts run `blood build -o` with the platform's executable path.
[package.blood](../package.blood) selects the entry point, C sources and
system libraries. The scripts also copy the TDLib library, [LICENSE](../LICENSE)
and [third-party notices](../licenses/README.md) into `dist/`. Keep them
together. `doctor` should print `TDLib 1.8.73 ready` without signing in.

## Dependency verification

| Dependency | Pin and verification |
| --- | --- |
| Blood 0.0.28 | The [GitHub Actions workflow](../.github/workflows/ci.yml) checks each compiler archive against the SHA-256 from the [upstream release](https://github.com/anomalyco/blood/releases/tag/v0.0.28). |
| TDLib 1.8.73 | The build scripts verify the SHA-256 of the platform-specific `@prebuilt-tdlib` npm archive at version `0.1008073.0` before extracting `libtdjson.so` or `tdjson.dll`. |

If a checksum fails, stop and compare the requested version, source and
digest with the upstream distribution. When upgrading, review the source
and license changes, update both platform pins, and rerun the
[test suite](testing.md). Keep the Blood pin in the package and CI aligned.

## Package and test locally

Run [package.py](../scripts/package.py) after building. It uses only the
Python 3 standard library. Use `python3 scripts/package.py` on Linux or
`python scripts/package.py` on Windows.

The script reads the version in `package.blood` and packages the executable,
TDLib, `LICENSE` and the third-party notices from `dist/`. It extracts the
archive in a temporary directory and runs the extracted executable with
`--version` and `doctor`. The archive appears in `build/` after those checks
pass. If the version check fails, compare the package version with
`APP_VERSION` in [main.blood](../main.blood). The CLI and the TDLib
[application version](../account.blood) use that constant.

## Publish a prerelease

A new `vX.Y.Z` tag starts the [Release workflow](../.github/workflows/release.yml).
Every release created this way is marked **Pre-release** and excluded from
**Latest**. Branch pushes and pull requests run the same build, test and
package checks without publishing.

1. Update `version` in `package.blood` and `APP_VERSION` in `main.blood`.
   Use three numeric components without a leading `v`.
2. Add `docs/releases/X.Y.Z.md`. GitHub displays that file as the release
   notes. Use absolute links to the tagged revision as in the
   [0.1.0 notes](releases/0.1.0.md). Update the download links in the
   project README and [installation guide](installation.md).
3. Push the changes to `main` and review both jobs in
   [CI](https://github.com/rantri/BloodTelegramDownloader/actions/workflows/ci.yml).
   Run the relevant [manual checks](testing.md#optional-manual-checks).
4. Tag the tested commit and push just that tag. For example, the first
   prerelease used the following commands from the tested revision.

```sh
git tag v0.1.0 HEAD
git push origin refs/tags/v0.1.0
```

The workflow calls CI on the tagged revision. Packaging rejects a tag that
differs from the package version. Only the publishing job has write access.
It downloads both verified archives, generates `SHA256SUMS.txt`, reads the
release notes from the tested commit and checks that the tag still points
to that commit. The GitHub CLI uses the workflow's built-in `GITHUB_TOKEN`.
No Telegram account or personal access token is required.

Check the [Releases page](https://github.com/rantri/BloodTelegramDownloader/releases)
for a Windows ZIP, a Linux tar.gz and the combined checksum file. Follow
the [installation steps](installation.md#use-a-portable-package) with the
published files to verify each download.

## If publication fails

Review the failing step in [Release runs](https://github.com/rantri/BloodTelegramDownloader/actions/workflows/release.yml).
For a transient failure, check whether a release or draft already exists
before rerunning. Inspect any partial draft and its assets. The workflow
uses `gh release create` and will leave an existing public release intact.
If a fix needs a new commit, prepare a new version and tag so that existing
download URLs continue to identify the same files.
