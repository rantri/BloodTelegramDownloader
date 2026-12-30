#Requires -Version 7.4
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

if (-not $IsWindows -or [System.Runtime.InteropServices.RuntimeInformation]::ProcessArchitecture -ne 'X64') {
    throw 'Run this build in x64 PowerShell on Windows.'
}

$archive = 'win32-x64-0.1008073.0.tgz'
$sha256 = '99a09a31585aea081f8f98385497ce9aa27066582899d80ca5850eefef8b8c02'
$stage = [System.IO.Directory]::CreateTempSubdirectory('btd-').FullName
Push-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
try {
    $download = Join-Path $stage $archive
    Invoke-WebRequest -Uri "https://registry.npmjs.org/@prebuilt-tdlib/win32-x64/-/$archive" -OutFile $download -MaximumRetryCount 3
    if ((Get-FileHash -LiteralPath $download -Algorithm SHA256).Hash -ne $sha256) {
        throw 'TDLib checksum mismatch. The downloaded package was discarded.'
    }
    tar.exe -xzf $download -C $stage package/tdjson.dll

    New-Item -ItemType Directory -Path dist/licenses -Force | Out-Null
    blood build -o dist/BloodTelegramDownloader.exe
    Copy-Item -LiteralPath (Join-Path $stage 'package/tdjson.dll') -Destination dist/
    Copy-Item -LiteralPath LICENSE -Destination dist/
    Copy-Item -Path licenses/* -Destination dist/licenses/
} finally {
    Pop-Location
    Remove-Item -LiteralPath $stage -Recurse -Force
}
