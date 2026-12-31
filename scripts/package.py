"""Package the native build and run offline checks against a fresh extraction."""

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[1]
APP = "BloodTelegramDownloader"


def package_version():
    manifest = (ROOT / "package.blood").read_text(encoding="utf-8")
    versions = re.findall(r'^\s*version:\s*"([^"]+)"\s*$', manifest, re.MULTILINE)
    if len(versions) != 1 or not re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", versions[0]):
        raise SystemExit("Expected a single X.Y.Z version in package.blood")
    version = versions[0]
    ref = os.environ.get("GITHUB_REF", "")
    if ref.startswith("refs/tags/") and ref != f"refs/tags/v{version}":
        raise SystemExit(f"Tag {ref} does not match package version {version}")
    return version


def main():
    version = package_version()
    if sys.platform == "win32":
        exe, lib, suffix = APP + ".exe", "tdjson.dll", "windows-x64.zip"
    elif sys.platform == "linux":
        exe, lib, suffix = APP, "libtdjson.so", "linux-x86_64.tar.gz"
    else:
        raise SystemExit("Build on Windows x64 or Linux x86-64")

    # Include only the release files. Ignore other build products in dist.
    dist = ROOT / "dist"
    files = [Path(exe), Path(lib), Path("LICENSE")]
    files.extend(sorted(p.relative_to(ROOT) for p in (ROOT / "licenses").iterdir()))
    for path in files:
        source = dist / path
        if source.is_symlink() or not source.is_file() or not source.stat().st_size:
            raise SystemExit(f"Missing or invalid build output: {source}")

    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    name = f"{APP}-{version}-{suffix}"
    with tempfile.TemporaryDirectory(dir=build) as staging:
        archive = Path(staging) / name
        if suffix.endswith(".zip"):
            with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as out:
                for path in files:
                    out.write(dist / path, path.as_posix())
        else:
            with tarfile.open(archive, "w:gz") as out:
                for path in files:
                    out.add(dist / path, path.as_posix(), recursive=False)

        unpacked = Path(staging) / "unpacked"
        shutil.unpack_archive(archive, unpacked)
        for option, expected in [("--version", f"{APP} {version}"), ("doctor", "TDLib 1.8.73 ready")]:
            output = subprocess.check_output([unpacked / exe, option], cwd=unpacked, text=True, timeout=30)
            if output.strip() != expected:
                raise SystemExit(f"{option} returned {output!r}, expected {expected!r}")
            print(expected)
        archive.replace(build / name)
    print(f"Verified build/{name}")


if __name__ == "__main__":
    main()
