"""Build a source-only Xcode archive matching the published Mac beta 2."""
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import json
import sys
import xml.etree.ElementTree as ET

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
APP = "2d8658cd1bc790a0644276e40f0349ec64ab4cd2f03c3f094158ee9554f38798"
GAME = "700f26cd1f0b5da32eeb27a53ff476ceac3fdb7cb85956b338c27403d259b2d0"
SOURCES = {
    "Mac/Live.swift": "6c7cae294470f54e7544f15aa2ae292bf41972cb1170c895a2f8355ca05e6b58",
    "Mac/Runtime.swift": "01fb11b0a3cdbb60588fee115a62cbeda4d9e4f4cd67ca1c61d736a46c73f498",
    "MacRide/Account.swift": "45f872f835d87f7f86158188a1febb8712f1a774889547df17ce3a4265769bc6",
    "MacRide/App.swift": "f1b35180f95908cf72dec27d9d05d9094204639664c1bb9a9fe9983734ea4073",
    "MacRide/Checks.swift": "a7d1374d48d14d69e7bc0052198599bd1309558ca56978e3605feb317451d7a7",
    "MacRide/Install.swift": "71b6b3e7517979a6417132f2faf94c8dcd74e056c2387cc711aa19b84fab2e3a",
    "MacRide/SensorSession.swift": "87f778f4867f9391a5f0c7e23d761446914c58f14bbad43963fb7c928ce34dd6",
    "MacRide/Trainer.swift": "96fac65b5fe6e07d7f9f59403b4ede0ce806e4d87bcad2333bee22e98f637dff",
    "MacRide/Info.plist": "4bb1cb557f2e674554c6e3667e8d700a2a0df3d04b2219024f7247b38ffd9711",
}


def package(launcher: Path, out: Path):
    if sha256(launcher.read_bytes()).hexdigest() != APP:
        raise ValueError("Mac beta 2 checksum mismatch")
    with ZipFile(launcher) as app:
        data = app.read("DRIV.app/Contents/Resources/project.json")
    manifest = json.loads(data)
    if manifest["tag"] != "mac-ride-beta-2" or manifest["sha256"] != GAME or len(set(manifest["ids"])) != 19:
        raise ValueError("Wrong game version")
    files = {"project.json": data, "LES-MEG.txt": (HERE / "LES-MEG.txt").read_bytes()}
    for path, digest in SOURCES.items():
        src = ROOT / path
        data = src.read_bytes()
        if sha256(data).hexdigest() != digest:
            raise ValueError(f"Source changed since beta 2: {path}")
        files[("Sources/" if src.suffix == ".swift" else "") + src.name] = data
    project = "DRIV.xcodeproj/project.pbxproj"
    content = (HERE / project).read_bytes()
    if any(marker in content for marker in (b"PBXShellScriptBuildPhase", b"PBXBuildRule",
                                             b"XCRemoteSwiftPackageReference", b"PBXLegacyTarget")):
        raise ValueError("Only standard Xcode targets with local files allowed")
    files[project] = content
    scheme = "DRIV.xcodeproj/xcshareddata/xcschemes/DRIV.xcscheme"
    if (HERE / scheme).exists():
        xml = (HERE / scheme).read_bytes()
        if ET.fromstring(xml).findall(".//ExecutionAction"):
            raise ValueError("Unexpected scheme action")
        files[scheme] = xml
    with ZipFile(out, "x") as z:
        for path, data in sorted(files.items()):
            data.decode("utf-8")
            item = ZipInfo("DRIV/" + path)
            item.create_system = 3
            item.external_attr = 0o100644 << 16
            z.writestr(item, data, compress_type=ZIP_DEFLATED)
    print("PASS Xcode sources only,", len(files), "non-executable text files,", out.stat().st_size, "bytes")


if __name__ == "__main__":
    package(Path(sys.argv[1]), Path(sys.argv[2]))
