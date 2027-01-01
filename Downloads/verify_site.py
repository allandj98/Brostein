"""Check public Brostein downloads for Norwegian and English browser preferences."""
import hashlib
import json
import sys
import urllib.parse
import urllib.request
from html.parser import HTMLParser
from pathlib import Path

SETTINGS = json.loads((Path(__file__).resolve().parents[1] / "settings/site.json").read_text(encoding="utf-8"))
ORIGIN = SETTINGS["website"]
PATHS = SETTINGS["paths"]
DOWNLOADS = SETTINGS["downloads"]
RELEASES = "https://github.com/allandj98/Brostein/releases/download/"
LAUNCHERS = {"mac": "Brostein-Mac-f4ab80b-notarized.dmg", "windows": "DRIV-Launcher-Windows.exe"}
MAC_SUM = "Brostein-Mac-f4ab80b-notarized.sha256"
SUMS = "SHA256SUMS.txt"


def asset(platform, name):
    release = DOWNLOADS[platform]
    file = release["files"][name]
    return RELEASES + release["tag"] + "/" + name, file["bytes"], file["sha256"]


class Page(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []
        self.open_link = None
        self.lang = ""
        self.rides = []
        self.photos = []

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if tag == "a":
            self.open_link = [attrs.get("href") or "", attrs.get("aria-label") or ""]
        elif tag == "html":
            self.lang = attrs.get("lang", "")
        elif tag == "li" and "data-ride" in attrs:
            self.rides.append(attrs["data-ride"])
        elif tag == "img" and (attrs.get("src") or "").startswith("/rides/"):
            self.photos.append(attrs["src"])

    def handle_data(self, data):
        if self.open_link:
            self.open_link[1] += " " + data.strip()

    def handle_endtag(self, tag):
        if self.open_link and tag == "a":
            self.links.append(self.open_link)
            self.open_link = None


class Secure(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, url):
        if not url.startswith("https://"):
            raise ValueError("Unexpected redirect scheme")
        return super().redirect_request(req, fp, code, msg, headers, url)


def fetch(url, limit, language=None):
    headers = {"User-Agent": "Brostein-Download-Check/2.0", "Cache-Control": "no-cache"}
    if language:
        headers["Accept-Language"] = language
    req = urllib.request.Request(url, headers=headers)
    with urllib.request.build_opener(Secure).open(req, timeout=30) as response:
        data = response.read(limit+1)
        if response.status != 200 or len(data) > limit:
            raise ValueError("Unexpected response length or status")
        return data


def check_page(language):
    page = fetch(ORIGIN + "/", 4_000_000, language).decode()
    html = Page()
    html.feed(page)
    links = {href for href, _ in html.links}
    expected = set()
    for platform, name in LAUNCHERS.items():
        url = asset(platform, name)[0]
        if not any(href == url and platform in label.lower() for href, label in html.links):
            raise ValueError("Missing or mislabeled launcher for " + platform)
        expected.update((url, asset(platform, MAC_SUM if platform == "mac" else SUMS)[0]))
    # Compare complete URLs, including the owner, repository, tag and filename.
    actual = {url for url in links if urllib.parse.urlsplit(url).path.rsplit("/", 1)[-1]
              in {*LAUNCHERS.values(), MAC_SUM, SUMS, "DRIV-Xcode.zip", "DRIV-Launcher-Mac.zip"}}
    if actual != expected:
        raise ValueError("Stale or missing launcher, Xcode or checksum URL")
    if "Gatekeeper" in page or "Developer ID" not in page or "Apple Silicon" not in page or any("developer.apple.com/xcode" in url for url in links):
        raise ValueError("Check Mac requirements and notarization notice")
    if PATHS["play"] in links or any("DRIV-Nett.html" in href for href in links):
        raise ValueError("Unexpected browser game link")
    if PATHS["controls"] not in links:
        raise ValueError("Controls tab missing")
    if (len(set(html.rides)) != len(html.rides) or len(html.rides) != 50
            or not {"tryvann", "hamar-gasbu", "rvvblue", "calperates"}.issubset(html.rides)):
        raise ValueError("Incomplete or duplicate route cards")
    if len(set(html.photos)) < 12:
        raise ValueError("Missing featured photos")
    print("PASS", language, "served", html.lang, "all four release URLs,", len(html.rides), "route cards")
    return set(html.photos)


def check_downloads():
    content = {}
    for platform, name in LAUNCHERS.items():
        checksums = {}
        for filename in (name, MAC_SUM if platform == "mac" else SUMS):
            url, size, digest = asset(platform, filename)
            data = fetch(url, size)
            if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
                raise ValueError("Download does not match release " + platform + "/" + filename)
            if filename in (SUMS, MAC_SUM):
                lines = sorted(data.decode("ascii").splitlines())
                if lines != sorted(h + "  " + f for f, h in checksums.items()):
                    raise ValueError("Incorrect checksum entries for " + platform)
            else:
                content[filename] = data
                checksums[filename] = digest
            print("PASS", platform, filename, size, digest, flush=True)
    exe = content[LAUNCHERS["windows"]]
    offset = int.from_bytes(exe[60:64], "little")
    if not exe.startswith(b"MZ") or exe[offset:offset+6] != b"PE\0\0\x64\x86":
        raise ValueError("Unexpected Windows x64 executable")
    if content[LAUNCHERS["mac"]][-512:-508] != b"koly":
        raise ValueError("Unexpected Mac disk image")


def main():
    # The website may choose the same default locale for both preferences.
    # Verify its actual server-rendered links each time, then download each file once.
    photos = set()
    for language in ("nb-NO,nb;q=0.9", "en-US,en;q=0.9"):
        photos.update(check_page(language))
    check_downloads()
    # Use URLs from the current deployment. Photo versions change independently of the launchers.
    for path in sorted(photos):
        data = fetch(ORIGIN + path, 2_000_000)
        if not data.startswith(b"\xff\xd8\xff") or not data.endswith(b"\xff\xd9"):
            raise ValueError("Invalid route photo")
    print("PASS", len(photos), "current route photos")
    controls = fetch(ORIGIN + PATHS["controls"], 4_000_000).decode()
    if "Zwift Bike" not in controls or "Cycling Power" not in controls or "Downloads/Streaming.md" not in controls:
        raise ValueError("Controls page missing")
    print("PASS Controls tab")


if __name__ == "__main__":
    try:
        main()
    except Exception as err:
        # Avoid exposing temporary signed URLs in CI logs.
        sys.exit("Site verification failed: " + (str(err) if type(err) is ValueError else type(err).__name__))
