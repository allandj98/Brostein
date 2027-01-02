"""Run with the pinned Sparkle archive on a Mac. No account, Keychain or live feed."""
import base64
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import plistlib
import secrets
import subprocess
import sys
import tempfile
import threading

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
import updates


class LocalFeed(BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200)
        self.send_header("Content-Type", "application/xml")
        self.end_headers()
        self.wfile.write(self.server.content)


def check(work, archive):
    sdk = work / "sdk"
    updates.unpack(archive, sdk)
    probe = work / "Probe.app"
    binary = probe / "Contents/MacOS/Probe"
    binary.parent.mkdir(parents=True)
    subprocess.run(["xcrun", "swiftc", "-parse-as-library", "-F", sdk,
                    "-Xlinker", "-rpath", "-Xlinker", "@executable_path/../Frameworks",
                    root / "Updates.swift", root / "Tests/UpdateProbe.swift", "-o", binary], check=True)
    (probe / "Contents/Resources").mkdir()
    updates.IDENTIFIER = "no.brostein.probe.t" + secrets.token_hex(5)
    info = dict(CFBundleIdentifier=updates.IDENTIFIER, CFBundleExecutable="Probe",
                CFBundleName="Probe", CFBundlePackageType="APPL", CFBundleShortVersionString="0.5.1",
                CFBundleVersion="501.0", LSMinimumSystemVersion="14.0")
    plist = probe / "Contents/Info.plist"
    plist.write_bytes(plistlib.dumps(info))
    updates.embed(probe, sdk)
    key = work / "temporary"
    key.write_bytes(base64.b64encode(secrets.token_bytes(32)))
    public = subprocess.check_output([binary, key], text=True).strip()
    info = plistlib.loads(plist.read_bytes())
    item = work / "Brostein-0.5.2-Mac-arm64.zip"
    item.write_bytes(b"metadata probe")
    signer = [sdk / "bin/sign_update", "-f", key]
    with HTTPServer(("127.0.0.1", 0), LocalFeed) as http:
        updates.RELEASES = f"http://127.0.0.1:{http.server_port}/"
        feed = updates.feed(item, dict(info, CFBundleShortVersionString="0.5.2",
                            CFBundleVersion="502.0"), "a"*40, signer)
        info.update(SUPublicEDKey=public, SUEnableAutomaticChecks=False,
                    SUFeedURL=updates.RELEASES + "appcast.xml")
        plist.write_bytes(plistlib.dumps(info))
        subprocess.run(["codesign", "--force", "--sign", "-", probe], check=True)
        threading.Thread(target=http.serve_forever, daemon=True).start()
        try:
            for content, expected in [(feed.read_bytes(), 0),
                                      (feed.read_bytes().replace(b"502.0", b"503.0"), 4)]:
                http.content = content
                result = subprocess.run([binary], timeout=22)
                if result.returncode != expected:
                    raise ValueError(f"Unexpected Sparkle result {result.returncode}")
        finally:
            http.shutdown()


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        check(Path(folder), Path(sys.argv[1]).resolve(strict=True))
