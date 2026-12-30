"""Linux CLI regression tests. Build first, then run python3 tests/integration.py."""

import base64
import fcntl
import json
import os
from pathlib import Path
import pty
import select
import shutil
import stat
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
APP = "BloodTelegramDownloader"
LINK = "https://telegram.me/c/9000000001/7/42?t=10"
DATA = b"\x00video bytes\xff"
PROFILE = {
    "api_id": 12345,
    "api_hash": "0123456789abcdef" * 2,
    "phone": "+15550100000",
}


def message(number=42, video=True, can_save=True):
    content = {"@type": "messageText", "text": {"text": "no video"}}
    if video:
        content = {
            "@type": "messageVideo",
            "caption": {"text": "Unrelated caption"},
            "video": {
                "file_name": "Example Show 1x2.mp4",
                "mime_type": "video/mp4",
                "video": {"id": 123, "size": len(DATA)},
            },
        }
    return {
        "@type": "messageLinkInfo",
        "@extra": 1,
        "message": {"id": number << 20, "can_be_saved": can_save, "content": content},
    }


def interactive(binary, work, command, prompts):
    """Drive a real terminal, checking that secrets do not echo."""
    master, slave = pty.openpty()
    env = {"HOME": str(work), "XDG_DATA_HOME": str(work / "data"), "FAKE_LOGIN": "1"}
    try:
        with subprocess.Popen([binary, command], cwd=work, env=env, stdin=slave,
                              stdout=slave, stderr=slave) as process:
            transcript = b""
            try:
                for prompt, value in prompts:
                    while prompt not in transcript:
                        assert select.select([master], [], [], 5)[0], (command, prompt)
                        transcript += os.read(master, 4096)
                    os.write(master, value.encode() + b"\n")
                assert process.wait(timeout=5) == 0
                while select.select([master], [], [], 0)[0]:
                    transcript += os.read(master, 4096)
            finally:
                if process.poll() is None:
                    process.kill()
            for prompt, value in prompts:
                if prompt != b"API ID":
                    assert value.encode() not in transcript, prompt
    finally:
        os.close(slave)
        os.close(master)


def exercise(work):
    binary = work / "bin" / APP
    binary.parent.mkdir()
    shutil.copy(ROOT / "dist" / APP, binary)
    subprocess.run([
        os.getenv("BLOOD_CC", "cc"), "-std=c11", "-Wall", "-Wextra", "-Werror",
        "-shared", "-fPIC", ROOT / "tests/fake_td.c", "-o", binary.parent / "libtdjson.so",
    ], check=True)

    data = work / "data"
    profile = data / APP / "profile.json"
    cache = profile.parent / "td" / "video"
    destination = work / "Saved videos"
    destination.mkdir()
    trace = work / "requests.jsonl"
    file_event = {
        "@type": "file", "@extra": 1, "id": 123, "size": len(DATA),
        "local": {"path": str(cache), "is_downloading_completed": True, "downloaded_size": len(DATA)},
    }

    def run(code, *args, reply=None, cancel=False, output=None):
        trace.write_text("")
        env = {
            "HOME": str(work), "XDG_DATA_HOME": str(data), "FAKE_TRACE": str(trace),
            "FAKE_MESSAGE": json.dumps(reply or message()), "FAKE_FILE": json.dumps(file_event),
        }
        if cancel:
            env["FAKE_CANCEL"] = "1"
        result = subprocess.run(
            [binary, *args], cwd=work, env=env, stdin=subprocess.DEVNULL,
            capture_output=True, text=True, timeout=10,
        )
        assert result.returncode == code, (args, result.returncode, result.stderr)
        for secret in ("api_hash", "phone"):
            assert PROFILE[secret] not in result.stdout + result.stderr
        if output is not None:
            assert result.stdout == f"{output}\n", result.stdout
            assert output.read_bytes() == DATA
        elif code:
            assert not result.stdout and result.stderr, result
        assert not list(destination.glob("*.partial"))
        return [json.loads(line) for line in trace.read_text().splitlines()]

    download = ("download", LINK, destination.name)
    run(2, "download", "https://t.me.evil.example/channel/42", destination.name)
    run(5, "download", LINK, "missing-folder")
    run(3, *download)
    cache.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    run(130, "configure")  # Redirected input is not a terminal.
    interactive(binary, work, "configure", [
        (b"API ID", str(PROFILE["api_id"])), (b"API hash", PROFILE["api_hash"]),
        (b"Phone number", PROFILE["phone"]),
    ])
    saved = json.loads(profile.read_text())
    assert {k: saved[k] for k in PROFILE} == PROFILE
    assert len(base64.b64decode(saved["key"], validate=True)) == 32
    assert stat.S_IMODE(profile.stat().st_mode) == 0o600
    interactive(binary, work, "login", [
        (b"Email address", "test@example.invalid"), (b"Email verification code", "654321"),
        (b"Telegram verification code", "123456"), (b"Two-step verification password", 'fake"pass'),
    ])
    assert json.loads(profile.read_text()) == saved
    cache.write_bytes(DATA)

    # The Linux account lease is an exclusive lock on its directory.
    directory = os.open(profile.parent, os.O_DIRECTORY)
    try:
        fcntl.flock(directory, fcntl.LOCK_EX | fcntl.LOCK_NB)
        run(7, *download)
    finally:
        os.close(directory)

    for reply in (message(video=False), message(number=43), message(can_save=False)):
        requests = run(4, *download, reply=reply)
        assert [r["@type"] for r in requests] == ["getMessageLinkInfo"]
    run(6, *download, reply={"@type": "error", "@extra": 1, "code": 429, "message": "FLOOD_WAIT_20"})
    assert not list(destination.iterdir())

    base = destination / "Example.Show.S01E02.mp4"
    second = destination / "Example.Show.S01E02 (2).mp4"
    lookup, transfer = run(0, *download, output=base)
    assert lookup["url"] == "https://t.me/c/9000000001/42?single"
    assert transfer["file_id"] == 123 and transfer["synchronous"] is True
    assert lookup["@extra"] == transfer["@extra"] == 1

    base.write_bytes(b"previous")
    run(0, *download, output=second)
    assert base.read_bytes() == b"previous"
    run(130, *download, "--overwrite", cancel=True)
    assert base.read_bytes() == b"previous"
    cache.write_bytes(DATA[:-1])  # TDLib claims completion but the cached file is short.
    run(5, *download, "--overwrite")
    assert base.read_bytes() == b"previous"
    cache.write_bytes(DATA)
    run(0, *download, "--overwrite", output=base)

    run(0, "logout")
    assert not profile.exists() and not cache.parent.exists()
    run(3, *download)
    assert set(destination.iterdir()) == {base, second}
    assert base.read_bytes() == second.read_bytes() == DATA


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="btd-cli-") as folder:
        exercise(Path(folder).resolve())
    print("CLI integration tests passed")
