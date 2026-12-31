# Installation and upgrades

[Documentation](README.md)

For the [v0.1.0 prerelease](https://github.com/rantri/BloodTelegramDownloader/releases/tag/v0.1.0),
choose the [portable package](#use-a-portable-package) for your system.
GitHub's **Source code** archives and **Code → Download ZIP** contain the
files for [building from source](#build-from-source).

## Use a portable package

Download your archive and [SHA256SUMS.txt](https://github.com/rantri/BloodTelegramDownloader/releases/download/v0.1.0/SHA256SUMS.txt)
into the same empty folder. Open a terminal there. The commands below check
the archive before extracting it. If the checksum fails, stop and download
both files again from the same release.

### Windows 10 or 11 x64

Download the [Windows ZIP](https://github.com/rantri/BloodTelegramDownloader/releases/download/v0.1.0/BloodTelegramDownloader-0.1.0-windows-x64.zip)
for the desktop app and CLI. Run in PowerShell.

```powershell
$ErrorActionPreference = 'Stop'
$archive = 'BloodTelegramDownloader-0.1.0-windows-x64.zip'
$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
if ((Get-Content -LiteralPath SHA256SUMS.txt) -notcontains "$hash  $archive") {
    throw 'Checksum mismatch.'
} else {
    Expand-Archive -LiteralPath $archive -DestinationPath BloodTelegramDownloader-0.1.0
    Set-Location BloodTelegramDownloader-0.1.0
    ./BloodTelegramDownloader.exe doctor
}
```

Open `BloodTelegramDownloader.exe` to use the desktop app. Windows may need
the [Visual C++ x64 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).

### Linux x86-64 with glibc

Download the [Linux tar.gz](https://github.com/rantri/BloodTelegramDownloader/releases/download/v0.1.0/BloodTelegramDownloader-0.1.0-linux-x86_64.tar.gz)
for the CLI. Run in a shell with GNU `sha256sum` and `tar`.

```sh
archive=BloodTelegramDownloader-0.1.0-linux-x86_64.tar.gz
sha256sum --check --ignore-missing SHA256SUMS.txt &&
  mkdir BloodTelegramDownloader-0.1.0 &&
  tar -xzf "$archive" -C BloodTelegramDownloader-0.1.0 &&
  cd BloodTelegramDownloader-0.1.0 &&
  ./BloodTelegramDownloader doctor
```

### Check the extracted files

Keep the following files together in a folder only trusted users can modify.
The app runs without a Blood, .NET, Python or Node.js installation.

| Windows | Linux |
| --- | --- |
| `BloodTelegramDownloader.exe` | `BloodTelegramDownloader` |
| `tdjson.dll` | `libtdjson.so` |
| `LICENSE` and `licenses/` | `LICENSE` and `licenses/` |

When `doctor` reports `TDLib 1.8.73 ready`, continue to
[your first download](getting-started.md#2-sign-in-and-save).
For errors, see [Troubleshooting](troubleshooting.md#check-the-installation).

## Build from source

| System | Available interfaces | Build environment |
| --- | --- | --- |
| Windows 10 or 11 x64 | Desktop and command line | x64 PowerShell 7.4+, Visual Studio Build Tools, Windows SDK, LLVM |
| Linux x86-64 with glibc | Command line | Bash, Clang, C development tools, curl, tar and sha256sum |

Both builds need **Blood 0.0.28**, **Clang 16 or later** and internet
access to fetch TDLib. Use a recent x86-64 CPU for the default builds.
Blood's [system requirements](https://github.com/anomalyco/blood/tree/v0.0.28#readme)
list Intel Haswell or AMD Zen or newer for Linux. A Linux executable may
require the glibc version of its build environment. If you see a missing
`GLIBC_` version, build on the target system.

Install Git and the tools for your platform. If you already have the pinned
version of Blood on your `PATH`, skip the compiler download. Keep Blood's
standard library alongside the compiler in the layout supplied by the
[official release](https://github.com/anomalyco/blood/releases/tag/v0.0.28).
The checksums below match the [CI workflow](../.github/workflows/ci.yml).

### Windows

1. In Visual Studio Installer, install **Desktop development with C++**
   and the Windows 10 or 11 SDK. Install LLVM with `clang.exe` and
   `lld-link.exe` available on `PATH`.
2. Open the **x64 Native Tools Command Prompt** for Visual Studio and run
   `pwsh` to start PowerShell 7.4 or later with the x64 build tools loaded.
   See [Blood on Windows](https://github.com/anomalyco/blood/blob/v0.0.28/docs/windows-bootstrap.md)
   for toolchain details.
3. In a fresh working folder, download and verify the compiler. The `PATH`
   change applies to this terminal.

```powershell
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$release = 'https://github.com/anomalyco/blood/releases/download/v0.0.28'
$archive = 'blood-0.0.28-windows-x86_64.zip'
Invoke-WebRequest "$release/$archive" -OutFile $archive
if ((Get-FileHash $archive -Algorithm SHA256).Hash -ne '096ab95093b94792736121437f43f5eed7a240d14030196c126db79dd1f6aa0b') {
    throw 'Blood checksum mismatch.'
}
$root = Join-Path $PWD 'blood-0.0.28'
Expand-Archive -LiteralPath $archive -DestinationPath $root
$env:PATH = "$root\bin;$env:PATH"
```

In the same terminal, build the app and open the output folder.

```powershell
blood --version
clang.exe --version
git clone https://github.com/rantri/BloodTelegramDownloader.git
Set-Location BloodTelegramDownloader
./scripts/build.ps1
Set-Location dist
./BloodTelegramDownloader.exe doctor
```

### Linux

On Ubuntu 24.04, install the build tools with the following commands.
On other glibc distributions, use equivalent packages.

```sh
sudo apt-get update
sudo apt-get install git build-essential clang-19 curl ca-certificates tar gzip coreutils
export BLOOD_CC=/usr/bin/clang-19
```

In a fresh working directory, download and verify Blood. The `PATH` and
`BLOOD_CC` changes apply to this shell. If you open another terminal, set
them again or add them to your shell configuration.

```sh
release=https://github.com/anomalyco/blood/releases/download/v0.0.28
archive=blood-0.0.28-linux-x86_64.tar.gz
digest=6722f48ec0407017595c0539682077132385607710f1657e3766884a6483365b
curl -fsSL "$release/$archive" -o "$archive" &&
  printf '%s  %s\n' "$digest" "$archive" | sha256sum --check - &&
  mkdir blood-0.0.28 &&
  tar -xzf "$archive" -C blood-0.0.28 &&
  export PATH="$PWD/blood-0.0.28:$PATH"
```

Check that the checksum passed. In the same shell, verify that Blood
reports `0.0.28` before cloning and building.

```sh
blood --version
git clone https://github.com/rantri/BloodTelegramDownloader.git
cd BloodTelegramDownloader
./scripts/build.sh
cd dist
./BloodTelegramDownloader doctor
```

Both scripts download a platform-specific TDLib archive, verify its SHA-256
and extract the library. If verification fails, stop and follow the
[dependency checks](build-and-release.md#dependency-verification).

## Verify and upgrade

Run `./BloodTelegramDownloader.exe doctor` on Windows or
`./BloodTelegramDownloader doctor` on Linux from the app folder.
Expect `TDLib 1.8.73 ready` for version 0.1.0. This is an offline check.
If it fails, see [Troubleshooting](troubleshooting.md#check-the-installation).
Once it passes, continue to [your first download](getting-started.md#2-sign-in-and-save).

To upgrade, finish the queue and exit the app, including any tray instance.
Build the new revision or extract the new package in a separate folder.
Run `doctor` there before changing shortcuts or scripts. Keep the
[account directory](security.md) and saved videos in their existing locations.
Use the same OS account to reuse the saved session.
