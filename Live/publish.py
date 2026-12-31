"""Publish immutable route objects before switching the beta manifest on GitHub."""
import base64
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from http.client import HTTPException
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import threading
import time
import urllib.error
import urllib.request

REPO = "allandj98/Brostein"
TAG = "driv-data-1"
CHANNEL = "driv-live"
POINTER = "driv-feed"
LOCK = threading.Lock()
NEXT = 0.0


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def pace(delay=0):
    # Spread uploads across the minute, even when a worker needs a retry.
    global NEXT
    with LOCK:
        now = time.monotonic()
        if delay:
            NEXT = max(NEXT, now + delay)
        else:
            time.sleep(max(0, NEXT - now))
            NEXT = time.monotonic() + 1.0


def api(path, *, binary=None, put=None, optional=False):
    host = "uploads" if binary is not None else "api"
    method = "POST" if binary is not None else ("PUT" if put is not None else "GET")
    data = json.dumps(put).encode() if put is not None else binary
    req = urllib.request.Request(f"https://{host}.github.com/repos/{REPO}/{path}", data=data,
                                 method=method, headers={
        "Authorization": "Bearer " + os.environ["GH_TOKEN"],
        "Accept": "application/vnd.github+json",
        "User-Agent": "driv-live",
        "Content-Type": "application/octet-stream" if binary is not None else "application/json",
    })
    opener = urllib.request.build_opener(NoRedirect)
    for attempt in range(6):
        if method == "POST":
            pace()
        try:
            with opener.open(req, timeout=120) as res:
                return json.load(res)
        except urllib.error.HTTPError as error:
            if error.code == 404 and optional:
                return None
            if method == "PUT" or attempt == 5 or error.code not in (403, 429, 500, 502, 503, 504):
                raise
            if error.code in (403, 429):
                wait = max(int(error.headers.get("Retry-After", 0)), 60 * (attempt + 1))
                if error.headers.get("X-RateLimit-Remaining") == "0":
                    wait = max(wait, int(error.headers.get("X-RateLimit-Reset", 0)) - time.time() + 2)
                print("GitHub rate limit, waiting", round(wait), "seconds", flush=True)
                pace(wait)
                time.sleep(wait)
                continue
        except (OSError, HTTPException):
            if method == "PUT" or attempt == 5:
                raise
        time.sleep(2 ** (attempt + 1))


def release(source):
    path = f"releases/tags/{TAG}"
    info = api(path, optional=True)
    if info is None:
        subprocess.run(["gh", "release", "create", TAG, "--repo", REPO,
                        "--target", source, "--prerelease", "--title", "DRIV • Rutedata 1",
                        "--notes", "Rutedata for DRIV beta. Launcheren henter filene automatisk."],
                       check=True)
        info = api(path)
    if (info["tag_name"] != TAG or info["draft"] or not info["prerelease"]
            or info.get("immutable")):
        raise ValueError("Expected an editable beta data release")
    return int(info["id"])


def inventory(release_id):
    result = {}
    page = 1
    while True:
        items = api(f"releases/{release_id}/assets?per_page=100&page={page}")
        result.update({a["name"]: a for a in items})
        if len(items) < 100:
            return result
        page += 1


def verify(asset, digest, size):
    if not asset or (asset["name"], asset["state"], asset["size"], asset["digest"]) != (
            digest, "uploaded", size, "sha256:" + digest):
        raise ValueError(f"Missing or mismatched release object {digest}")


def upload(directory, release_id, files):
    assets = inventory(release_id)
    expected = {}
    for item in files:
        name, size = item["sha256"], item["size"]
        if not re.fullmatch("[0-9a-f]{64}", name) or size <= 0 or expected.setdefault(name, size) != size:
            raise ValueError("Invalid object")
        if name in assets:
            verify(assets[name], name, size)
    missing = sorted(expected.keys() - assets.keys(), key=expected.get, reverse=True)
    print(f"{len(expected)} objects, {len(missing)} new", flush=True)
    if not missing:
        return

    def send(name):
        path = directory / name
        if path.is_symlink() or not path.is_file():
            raise ValueError(name)
        data = path.read_bytes()
        if sha256(data).hexdigest() != name or len(data) != expected[name]:
            raise ValueError(name)
        try:
            asset = api(f"releases/{release_id}/assets?name={name}", binary=data)
        except urllib.error.HTTPError as error:
            if error.code != 422:
                raise
            # A previous upload may have succeeded just before a connection loss.
            asset = inventory(release_id).get(name)
        verify(asset, name, expected[name])

    with ThreadPoolExecutor(max_workers=3) as pool:
        for n, _ in enumerate(pool.map(send, missing), 1):
            if n % 20 == 0 or n == len(missing):
                print(f"Uploaded {n}/{len(missing)}", flush=True)
    verified = inventory(release_id)
    for name, size in expected.items():
        verify(verified.get(name), name, size)


def publish(folder):
    if (os.environ["GITHUB_REPOSITORY"] != REPO or os.environ["GITHUB_EVENT_NAME"] != "push"
            or os.environ["GITHUB_REF"] != f"refs/heads/{CHANNEL}"):
        raise RuntimeError("Not a beta push")
    source, sequence = os.environ["GITHUB_SHA"], int(os.environ["GITHUB_RUN_ID"])
    raw = (folder / "live.json").read_bytes()
    manifest = json.loads(raw)
    if (manifest["schema"] != 1 or not 0 < sequence < 2**63 or manifest["sequence"] != sequence
            or manifest["source"] != source or not re.fullmatch("[0-9a-f]{40}", source)
            or not manifest["files"] or not manifest["routes"] or len(raw) >= 1_000_000):
        raise ValueError("Invalid generated manifest")

    def current():
        return api(f"git/ref/heads/{CHANNEL}")["object"]["sha"] == source

    if not current():
        print("Newer source already available")
        return
    upload(folder / "objects", release(source), manifest["files"])
    # Use the blob SHA as a compare-and-swap. Never retry the final PUT blindly.
    old = api(f"contents/live.json?ref={POINTER}", optional=True)
    message = f"DRIV live {sequence} {sha256(raw).hexdigest()}"
    body = dict(message=message, branch=POINTER, content=base64.b64encode(raw).decode())
    if old is not None:
        previous = json.loads(base64.b64decode(old["content"]))
        if previous["schema"] != 1:
            raise ValueError("Unknown pointer version")
        if previous["sequence"] >= sequence:
            print("Current beta sequence is already equal or newer")
            return
        body["sha"] = old["sha"]
    if not current():
        print("Newer source available after upload, retaining previous pointer")
        return
    result = api("contents/live.json", put=body)
    print("Published beta commit", result["commit"]["sha"])


if __name__ == "__main__":
    publish(Path(sys.argv[1]))
