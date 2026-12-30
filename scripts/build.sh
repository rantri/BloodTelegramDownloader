#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")/.."

if [[ $(uname -sm) != 'Linux x86_64' ]] || ! getconf GNU_LIBC_VERSION >/dev/null 2>&1; then
    echo 'This build needs Linux x86-64 with glibc.' >&2
    exit 1
fi

# Keep the archive outside dist. Verify it before extracting the one native library.
archive=linux-x64-glibc-0.1008073.0.tgz
sha256=3f35c132c58afff6b0aff706bea24beb116fc0ca195c736a2872e57862e65089
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
curl -fsSL --retry 3 "https://registry.npmjs.org/@prebuilt-tdlib/linux-x64-glibc/-/$archive" -o "$stage/$archive"
(
    cd -- "$stage"
    printf '%s  %s\n' "$sha256" "$archive" | sha256sum --check -
    tar -xzf "$archive" package/libtdjson.so
)

mkdir -p dist/licenses
blood build -o dist/BloodTelegramDownloader
install -m 0644 "$stage/package/libtdjson.so" dist/libtdjson.so
install -m 0644 LICENSE dist/
install -m 0644 licenses/* dist/licenses/
