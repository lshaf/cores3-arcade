#!/usr/bin/env python3
"""
M5Burner upload helper for CoreS3 Arcade.

Reads the auth token from `.env` (`m5_token=...`) and posts the merged firmware
(builds/cores3-arcade.bin, produced by scripts/merge.py during `pio run`) to
http://m5burner-api.m5stack.com/api/admin/firmware, then auto-publishes.

Usage:
    python scripts/m5burner.py list                  # GET firmware index
    python scripts/m5burner.py upload <version>      # POST + publish
    python scripts/m5burner.py upload <version> --dry-run
    python scripts/m5burner.py publish <version>     # publish an already-uploaded version
"""
from __future__ import annotations

import argparse
import json
import os
import secrets
import sys
import urllib.error
import urllib.request
from pathlib import Path

API_URL = "http://m5burner-api.m5stack.com/api/admin/firmware"
ENV_KEY = "m5_token"

NAME     = "CoreS3 Arcade"
CATEGORY = "cores3"
AUTHOR   = "lshaf"
GITHUB   = ""
COVER    = "assets/menu-preview.jpg"   # listing cover image; "null" if missing
DESCRIPTION = (
    "A pocket arcade for the M5Stack CoreS3 — 14 single-player and 19 "
    "multiplayer games using the touchscreen, IMU, microphone and speaker.\n"
    "\n"
    "Solo & pass-and-play: Speed Tap, Memory, Math Blitz, Reaction, Snake, "
    "Pong, Tilt, Dodge, 2048, Flappy, Maze, plus mic games (Blow Plane, Shout, "
    "Balloon, Long Breath) and IMU games (Shake, Spin) and a Shake-Dice toy.\n"
    "Split-screen duels: Tap War, Reaction Duel, Catch Duel, Bomb Pass.\n"
    "\n"
    "Per-game high scores, adjustable volume/brightness, all on-device."
)


def repo_root() -> Path:
    return Path(__file__).resolve().parent.parent


def load_env(path: Path) -> dict[str, str]:
    if not path.is_file():
        return {}
    out: dict[str, str] = {}
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        k, _, v = line.partition("=")
        out[k.strip()] = v.strip().strip('"').strip("'")
    return out


def auth_token() -> str:
    env = load_env(repo_root() / ".env")
    token = os.environ.get(ENV_KEY) or env.get(ENV_KEY, "")
    if not token:
        sys.exit(f"error: {ENV_KEY} not set in .env or environment")
    return token


def request(method: str, url: str, *, token: str, body: bytes | None = None,
            content_type: str | None = None) -> tuple[int, bytes]:
    headers = {"m5_auth_token": token}
    if content_type:
        headers["Content-Type"] = content_type
    req = urllib.request.Request(url, data=body, method=method, headers=headers)
    try:
        with urllib.request.urlopen(req, timeout=120) as resp:
            return resp.status, resp.read()
    except urllib.error.HTTPError as exc:
        return exc.code, exc.read()


def build_multipart(fields: dict[str, str],
                    files: list[tuple[str, Path, str]]) -> tuple[bytes, str]:
    """fields: plain text form parts. files: (field, path, content_type) parts."""
    boundary = "----PyBoundary" + secrets.token_hex(8)
    parts: list[bytes] = []
    for name, value in fields.items():
        parts.append(f"--{boundary}\r\n".encode())
        parts.append(f'Content-Disposition: form-data; name="{name}"\r\n\r\n'.encode())
        parts.append(value.encode("utf-8"))
        parts.append(b"\r\n")
    for field, path, ctype in files:
        parts.append(f"--{boundary}\r\n".encode())
        parts.append(f'Content-Disposition: form-data; name="{field}"; '
                     f'filename="{path.name}"\r\n'.encode())
        parts.append(f"Content-Type: {ctype}\r\n\r\n".encode())
        parts.append(path.read_bytes())
        parts.append(b"\r\n")
    parts.append(f"--{boundary}--\r\n".encode())
    return b"".join(parts), f"multipart/form-data; boundary={boundary}"


def _print(status: int, body: bytes, indent: str = "  ") -> None:
    print(f"{indent}HTTP {status}")
    try:
        print(f"{indent}{json.dumps(json.loads(body), ensure_ascii=False)}")
    except json.JSONDecodeError:
        print(f"{indent}{body[:500].decode(errors='replace')}")


def _bin_path() -> Path:
    return repo_root() / "builds" / "cores3-arcade.bin"


def cmd_list(_a) -> int:
    status, body = request("GET", API_URL, token=auth_token())
    _print(status, body, indent="")
    return 0 if 200 <= status < 300 else 1


def cmd_upload(a) -> int:
    version = a.version
    bin_path = _bin_path()
    if not bin_path.is_file():
        sys.exit(f"error: {bin_path} not found — run `pio run` first (it merges the image)")
    needle = version.encode() + b"\x00"
    if needle not in bin_path.read_bytes():
        print(f"warning: version '{version}' not found inside the .bin "
              f"(no FIRMWARE_VERSION baked in) — uploading anyway")

    print(f"pre-flight ok: {bin_path.name} {bin_path.stat().st_size} bytes, version '{version}'")

    fields = {
        "name": NAME, "description": DESCRIPTION, "category": CATEGORY,
        "author": AUTHOR, "version": version, "github": GITHUB,
    }
    files = [("firmware", bin_path, "application/octet-stream")]
    cover_path = repo_root() / COVER
    if cover_path.is_file():
        files.append(("cover", cover_path, "image/jpeg"))
        print(f"cover: {cover_path.relative_to(repo_root())} {cover_path.stat().st_size} bytes")
    else:
        fields["cover"] = "null"
        print(f"cover: none ({COVER} missing) -> 'null'")

    if a.dry_run:
        print("--dry-run: not uploading")
        return 0

    token = auth_token()
    body, ctype = build_multipart(fields, files)
    print(f"\n-> POST {NAME} v{version}")
    status, resp = request("POST", API_URL, token=token, body=body, content_type=ctype)
    _print(status, resp)
    if not (200 <= status < 300):
        return 1
    try:
        data = json.loads(resp)
        fid = data.get("fid")
        tgt = next((v for v in data.get("versions", []) if v.get("version") == version), None)
        bin_id = tgt.get("file") if tgt else None
        if fid and bin_id:
            print(f"  -> PUT publish {bin_id}")
            ps, pb = request("PUT", f"{API_URL}/{fid}/publish/{bin_id}/1", token=token)
            _print(ps, pb, indent="    ")
    except (json.JSONDecodeError, AttributeError):
        print("  (cannot auto-publish: unexpected response)")
    return 0


def cmd_publish(a) -> int:
    token = auth_token()
    status, body = request("GET", API_URL, token=token)
    if status != 200:
        sys.exit(f"failed to fetch index: HTTP {status}")
    for fw in json.loads(body):
        if fw.get("name") != NAME:
            continue
        tgt = next((v for v in fw.get("versions", []) if v.get("version") == a.version), None)
        if not tgt:
            sys.exit(f"version '{a.version}' not uploaded yet")
        ps, pb = request("PUT", f"{API_URL}/{fw['fid']}/publish/{tgt['file']}/1", token=token)
        _print(ps, pb, indent="")
        return 0 if 200 <= ps < 300 else 1
    sys.exit(f"'{NAME}' not found in M5Burner; run `upload` first")


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list").set_defaults(func=cmd_list)
    up = sub.add_parser("upload"); up.add_argument("version"); up.add_argument("--dry-run", action="store_true"); up.set_defaults(func=cmd_upload)
    pub = sub.add_parser("publish"); pub.add_argument("version"); pub.set_defaults(func=cmd_publish)
    a = p.parse_args()
    return a.func(a)


if __name__ == "__main__":
    raise SystemExit(main())
