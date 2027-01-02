"""Build and sign the stable Mac update feed with the official Sparkle tools."""
import base64
import hashlib
from pathlib import Path
import plistlib
import re
import subprocess
import sys
from xml.etree import ElementTree as ET

VERSION = "2.11.2"
SHA = "5bf1bedbee125ed4de7fa2499969976ba5bd8e2a5bd0c2e3a6ad8757178ac528"
RELEASES = "https://github.com/allandj98/Brostein/releases/download/"
FEED = RELEASES + "brostein-mac-stable/appcast.xml"
ACCOUNT = "no.driv.mac.brostein.stable"
IDENTIFIER = "no.driv.mac.brostein.pilot"
NS = "http://www.andymatuschak.org/xml-namespaces/sparkle"
ET.register_namespace("sparkle", NS)


def unpack(archive, sdk):
    if hashlib.sha256(archive.read_bytes()).hexdigest() != SHA:
        raise ValueError("Wrong Sparkle archive")
    sdk.mkdir()
    subprocess.run(["/usr/bin/tar", "-xf", archive, "-C", sdk], check=True)


def embed(app, sdk):
    info = app / "Contents/Info.plist"
    data = plistlib.loads(info.read_bytes())
    if data["CFBundleIdentifier"] != IDENTIFIER:
        raise ValueError("Unexpected bundle")
    # Insert the actual public key on the signing Mac before sealing this app.
    data.update(SUFeedURL=FEED, SUEnableAutomaticChecks=True, SUAutomaticallyUpdate=True,
                SUVerifyUpdateBeforeExtraction=True, SURequireSignedFeed=True,
                SURequireFeedBundleIdentifier=True, SUSendProfileInfo=False)
    info.write_bytes(plistlib.dumps(data))
    dest = app / "Contents/Frameworks/Sparkle.framework"
    dest.parent.mkdir()
    subprocess.run(["/usr/bin/ditto", sdk / "Sparkle.framework", dest], check=True)
    (app / "Contents/Resources/Sparkle-LICENSE.txt").write_bytes((sdk / "LICENSE").read_bytes())


def configure(app, sdk):
    key = subprocess.check_output([sdk / "bin/generate_keys", "--account", ACCOUNT, "-p"], text=True).strip()
    if len(base64.b64decode(key, validate=True)) != 32:
        raise ValueError("Invalid public key")
    info = app / "Contents/Info.plist"
    data = plistlib.loads(info.read_bytes())
    if data["SUFeedURL"] != FEED or data.get("SUPublicEDKey", key) != key:
        raise ValueError("Wrong channel or key")
    data["SUPublicEDKey"] = key
    info.write_bytes(plistlib.dumps(data))
    return key


def feed(archive, info, revision, signer):
    version, build = info["CFBundleShortVersionString"], info["CFBundleVersion"]
    if (info["CFBundleIdentifier"] != IDENTIFIER or not re.fullmatch(r"[0-9a-f]{40}", revision)
            or not re.fullmatch(r"\d+\.\d+\.\d+", version)
            or not re.fullmatch(r"\d+(?:\.\d+){0,2}", build)
            or archive.name != f"Brostein-{version}-Mac-arm64.zip"):
        raise ValueError("Unexpected stable release")
    xml = archive.parent / "appcast.xml"
    if xml.exists():
        raise FileExistsError(xml)
    signature = subprocess.check_output([*signer, "-p", archive], text=True).strip()
    subprocess.run([*signer, "--verify", archive, signature], check=True)
    rss = ET.Element("rss", version="2.0")
    channel = ET.SubElement(rss, "channel")
    ET.SubElement(channel, "title").text = "Brostein · Mac"
    ET.SubElement(channel, f"{{{NS}}}bundleIdentifier").text = IDENTIFIER
    item = ET.SubElement(channel, "item")
    ET.SubElement(item, "title").text = "Brostein " + version
    for name, value in [("version", build), ("shortVersionString", version),
                        ("minimumSystemVersion", info["LSMinimumSystemVersion"])]:
        ET.SubElement(item, f"{{{NS}}}" + name).text = value
    url = RELEASES + f"mac-{version}-{revision[:7]}/" + archive.name
    ET.SubElement(item, "enclosure", {"url": url, "length": str(archive.stat().st_size),
                                     "type": "application/octet-stream", f"{{{NS}}}edSignature": signature})
    ET.ElementTree(rss).write(xml, encoding="utf-8", xml_declaration=True)
    subprocess.run([*signer, xml], check=True)
    subprocess.run([*signer, "--verify", xml], check=True)
    return xml


if __name__ == "__main__":
    {"unpack": unpack, "embed": embed}[sys.argv[1]](*map(Path, sys.argv[2:]))
