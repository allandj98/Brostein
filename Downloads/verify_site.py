"""Verify the two public download buttons, including bytes after redirects."""
import hashlib
from html.parser import HTMLParser
import sys
import urllib.parse
import urllib.request
import zipfile
import io

ORIGIN = "https://driv-allan.lovable.app"
ASSETS = {
    "DRIV-Launcher-Mac.zip": (700210, "e5456e2423474034f29a859de839b56a2eadd36ffc7c7a54f2acb69ca17d9a11"),
    "DRIV-Launcher-Windows.exe": (134656, "5e6d3ac3b4abf4934f5db0b30cdd4669a63435ceb2fcc0285dbf1b6ef1747356"),
}


PHOTOS = {
    "tryvann-1": "35faa8a4a1e7d9cc62f54653e53b0a2758cfd807fe328cec78c9a0ce6877473d",
    "kongsveien-1": "71c7603d5f0255cb8444e02f88cac2dd9c6267932f296d6b7f29126d459f9e8c",
    "kopparen-1": "ba2992f4a0bf7b207bf2172459a1e78a8b48e3c328fe0f0021c4f99e92324e1f",
    "hamar-gasbu-1": "fc1678a82d0aa335c16d869403c114caf3e8889b9b3dcefc37dc2f7997172d03",
    "torrox-gran-vuelta-1": "f044a5ac8f605b1046f22bfb7936288666dbb6d15e19ecbe9f572fd49d55f692",
    "torrox-frigiliana-2": "57b63ab5fdc49d6feeab41c1e7ecc1affea322f214e5078a705a1693325e0bd1",
    "lysebotn-opp-1": "27214cadea49ccaf457fa878a55ef903f6b2e77fe51fdb6c226ce788309dd706",
    "ghettodromen-1": "4e983b8b782f53719b1b306cfdda2a55ad3182fa9beaf494be98d4b86abbc747",
}


class Anchors(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []
        self.open_link = None

    def handle_starttag(self, tag, attrs):
        if tag == "a":
            attrs = dict(attrs)
            self.open_link = [attrs.get("href") or "", attrs.get("aria-label") or ""]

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


def fetch(url, limit):
    req = urllib.request.Request(url, headers={"User-Agent": "DRIV-Download-Check/1.0", "Cache-Control": "no-cache"})
    with urllib.request.build_opener(Secure).open(req, timeout=30) as response:
        data = response.read(limit+1)
        if response.status != 200 or len(data) > limit:
            raise ValueError("Unexpected response length or status")
        return data


def main():
    page = fetch(ORIGIN + "/", 4_000_000).decode()
    html = Anchors()
    html.feed(page)
    print("Landing page", len(page), "characters and", len(html.links), "links")
    for name, (size, digest) in ASSETS.items():
        platform = "windows" if "Windows" in name else "mac"
        hrefs = {href for href, label in html.links if platform in (label + " " + href).lower()
                 and href and not href.startswith("#")}
        valid = []
        for href in hrefs:
            url = urllib.parse.urljoin(ORIGIN + "/", href)
            tag = "mac-stream-beta-3" if platform == "mac" else "windows-stream-beta-3"
            if url == "https://github.com/allandj98/DRIV/releases/download/" + tag + "/" + name:
                valid.append(url)
        if not valid:
            raise ValueError("No working download link in HTML for " + platform)
        for url in valid:
            data = fetch(url, size)
            if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
                raise ValueError("Download does not match release: " + platform)
            if platform == "mac":
                with zipfile.ZipFile(io.BytesIO(data)) as package:
                    if not {"DRIV.app/Contents/MacOS/DRIV", "DRIV.app/Contents/Resources/project.json"}.issubset(package.namelist()) or package.testzip():
                        raise ValueError("Unexpected Mac archive")
            elif not data.startswith(b"MZ"):
                raise ValueError("Unexpected Windows executable")
            print("PASS", platform, name, size, digest, flush=True)


    links = set(href for href, _ in html.links)
    for url, size, digest in (
        ("https://github.com/allandj98/DRIV/releases/download/mac-stream-beta-3/DRIV-Xcode.zip", 56658, "e387bd76d1cfde562c2258fe283b9074a1833b53021121bbc6127e7ac2605beb"),
        ("https://github.com/allandj98/DRIV/releases/download/mac-stream-beta-3/SHA256SUMS.txt", 169, "a47f550e8cee0faefc1ac6dff739e6884acbed4a48fd446b6f0bcabe48d656af"),
        ("https://github.com/allandj98/DRIV/releases/download/windows-stream-beta-3/SHA256SUMS.txt", 92, "3dae8c78131d5a1f71be68aafac4af20cd9d80a4c5af5bc5c9d025822a5bc4c6"),
    ):
        if url not in links:
            raise ValueError("Missing Xcode project or checksum link")
        data = fetch(url, size)
        if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
            raise ValueError("Incorrect Xcode project or checksum file")
        if url.endswith(".zip"):
            with zipfile.ZipFile(io.BytesIO(data)) as package:
                if package.testzip() or not any(p.endswith("DRIV.xcodeproj/project.pbxproj") for p in package.namelist()):
                    raise ValueError("Invalid Xcode source package")
    print("PASS Xcode source archive and both checksum files")
    required = {
        "https://www.unrealengine.com/download",
        "https://developer.apple.com/xcode/resources/",
        "https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine",
        "https://developer.apple.com/documentation/xcode/downloading-and-installing-additional-xcode-components",
        "https://github.com/allandj98/DRIV/releases/download/mac-stream-beta-3/SHA256SUMS.txt",
        "https://github.com/allandj98/DRIV/releases/download/windows-stream-beta-3/SHA256SUMS.txt",
    }
    if not required.issubset(links) or "Unreal Engine 5.9" not in page or "Metal Toolchain" not in page:
        raise ValueError("Missing Mac requirements or hashes")
    if "/spill" in links or any("DRIV-Nett.html" in href for href in links):
        raise ValueError("Unexpected browser game link")
    print("PASS Unreal, Xcode and Metal links, both checksums, no browser game link")
    if page.count("data-ride=") != 19:
        raise ValueError("Route count mismatch")
    for name, digest in PHOTOS.items():
        path = "/rides/" + name + ".jpg"
        if path not in page or hashlib.sha256(fetch(ORIGIN + path, 600_000)).hexdigest() != digest:
            raise ValueError("Image mismatch " + name)
    print("PASS 19 routes and 8 screenshots")
    if not any(href == "/kontroller" for href, _ in html.links):
        raise ValueError("Controls tab missing")
    controls = fetch(ORIGIN + "/kontroller", 4_000_000).decode()
    if "Zwift Bike" not in controls or "Cycling Power" not in controls or "b32a200aa5f4725b0c8c5ce6d9375525b201a7f6/Downloads/Streaming.md" not in controls:
        raise ValueError("Controls page missing")
    print("PASS Controls tab")


if __name__ == "__main__":
    try:
        main()
    except Exception as err:
        # Avoid exposing a temporary signed URL in CI logs.
        sys.exit("Site verification failed: " + (str(err) if type(err) is ValueError else type(err).__name__))
