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

## Prepare a release candidate

Start from a clean checkout of one commit. Check the version in
[package.blood](../package.blood), the help and version output in
[main.blood](../main.blood), and `application_version` in
[account.blood](../account.blood). The examples use `0.1.0`.

On Linux, create a tar archive to preserve executable permissions.

```sh
mkdir -p build
archive=BloodTelegramDownloader-0.1.0-linux-x86_64.tar.gz
tar -czf "build/$archive" -C dist BloodTelegramDownloader libtdjson.so LICENSE licenses
(
  cd build || exit 1
  sha256sum "$archive" > "$archive.sha256"
  sha256sum --check "$archive.sha256"
)
```

On Windows, create a ZIP with the same layout.

```powershell
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path build -Force | Out-Null
$archive = 'build/BloodTelegramDownloader-0.1.0-windows-x64.zip'
$files = 'dist/BloodTelegramDownloader.exe', 'dist/tdjson.dll', 'dist/LICENSE', 'dist/licenses'
Compress-Archive -LiteralPath $files -DestinationPath $archive
$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $(Split-Path -Leaf $archive)" | Set-Content -LiteralPath "$archive.sha256" -Encoding ascii
```

## Before publishing

1. Review the Linux and Windows checks for the candidate commit. GitHub
   Actions runs on pushes and pull requests. Packaging and publication
   are manual.
2. Extract each archive into a fresh folder on the matching platform.
   Run `--version` and `doctor` there, then complete the relevant
   [manual checks](testing.md#optional-manual-checks).
3. Inspect the contents. Include only the executable, its sibling library
   and license files. Keep test binaries and [account data](security.md)
   out of the archive.
4. For an approved release, tag the tested commit as `v<version>` and
   attach the verified archives and their `.sha256` files to the GitHub
   release. Document supported platforms, changes and known limitations.
