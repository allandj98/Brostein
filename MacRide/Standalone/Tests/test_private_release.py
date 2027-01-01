"""Exercise the private Mac delivery contract without Apple services or keys."""
import json
import hashlib
from pathlib import Path
import plistlib
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import private_release as release


class PrivateDelivery(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.app = self.root / "Brostein.app"
        self.helper = self.app / release.HELPER
        for bundle, name in [(self.app, "Brostein"), (self.helper, "DrivOslo")]:
            binary = bundle / "Contents/MacOS" / name
            binary.parent.mkdir(parents=True)
            binary.write_bytes(bytes.fromhex("cffaedfe"))
        self.info = dict(CFBundleIdentifier="no.driv.mac.brostein.pilot", CFBundleExecutable="Brostein",
                         CFBundleShortVersionString="0.5.1", CFBundleVersion="501.2", LSMinimumSystemVersion="14.0")
        self.resources = self.app / "Contents/Resources"
        (self.resources / "Routes").mkdir(parents=True)
        self.manifest = dict(source="test", files=[], routes=[dict(id="tryvann")] * 67)
        self.rooms = dict(host="rides.example.org", port=443, courses={"tryvann": {}})
        self.save()

    def save(self):
        (self.app / "Contents/Info.plist").write_bytes(plistlib.dumps(self.info))
        (self.resources / "Routes/manifest.json").write_text(json.dumps(self.manifest))
        (self.resources / "Rooms.json").write_text(json.dumps(self.rooms))

    def test_no_local_development_endpoint_for_apple(self):
        for host in ["", "localhost", "127.0.0.1", "192.168.0.3", "rooms.test", "foo..bar", "https://x.com"]:
            with self.assertRaises(ValueError):
                release.endpoint({"BROSTEIN_ROOM_HOST": host})
        for port in [443, 45670]:
            self.assertEqual(release.endpoint(dict(BROSTEIN_ROOM_HOST="RIDES.example.org",
                                                   BROSTEIN_ROOM_PORT=str(port))), ("rides.example.org", port))
        with self.assertRaises(ValueError):
            release.endpoint(dict(BROSTEIN_ROOM_HOST="rides.example.org", BROSTEIN_ROOM_PORT="80"))

    def test_nested_code_and_only_game_sandboxed(self):
        library = self.helper / "Contents/UE/Driv.dylib"
        library.parent.mkdir()
        library.write_bytes(bytes.fromhex("cafebabe"))
        with patch.object(release, "run") as run:
            release.sign(self.app, "fixture")
        calls = [call.args for call in run.call_args_list]
        self.assertEqual([args[-1] for args in calls], [library, self.helper, self.app])
        self.assertEqual([args[-1] for args in calls if "--entitlements" in args], [self.helper])
        self.assertTrue(all("--deep" not in args and "--timestamp" in args and "runtime" in args for args in calls))

    def test_wrong_endpoint_or_build(self):
        def validate():
            release.validate(self.app, "test", "rides.example.org", 443)
        # Room catalog generation has separate tests. Compare against trusted expected values.
        with patch.object(release, "catalog", return_value=dict(self.rooms)):
            validate()
            self.rooms["port"] = 45670
            self.save()
            with self.assertRaises(ValueError):
                validate()
            self.rooms["port"] = 443
            self.manifest["source"] = "old"
            self.save()
            with self.assertRaises(ValueError):
                validate()
            self.manifest["source"] = "test"
            self.info["CFBundleVersion"] = "3"
            self.save()
            with self.assertRaises(ValueError):
                validate()

    def test_notary_rejection_never_releases_package(self):
        with patch.object(release, "run", return_value='{"status":"Invalid"}') as run, \
             patch.object(release, "sign"), patch.object(release, "verify"), patch.object(release, "validate"):
            with self.assertRaisesRegex(ValueError, "Not accepted"):
                release.distribute(self.app, self.root, "fixture", "profile", "test", "rides.example.org", 443)
        self.assertFalse((self.root / "Delivery").exists())
        self.assertFalse(any("staple" in c.args for c in run.call_args_list))

    def test_only_verified_archive_is_delivered(self):
        def fake(*args, **options):
            if args[:3] == ("xcrun", "notarytool", "submit"):
                return '{"status":"Accepted","id":"fixture"}'
            if args[:2] == ("ditto", "-c"):
                args[-1].write_bytes(b"private archive")
            if args[:2] == ("codesign", "--display"):
                if "--entitlements" in args:
                    return (release.HERE / "Game.entitlements").read_text()
                return ("Authority=Developer ID Application: Fixture\nTeamIdentifier=TEAMID1234\n"
                        "Timestamp=fixture\nCodeDirectory v=20500 flags=0x10000(runtime)\n")
            if args[0] == "spctl":
                self.assertFalse((self.root / "Delivery").exists())

        with patch.object(release, "run", side_effect=fake) as run, \
             patch.object(release, "sign"), patch.object(release, "validate"):
            release.distribute(self.app, self.root, "Fixture (TEAMID1234)", "profile", "test", "rides.example.org", 443)
        checks = [c.args[0] for c in run.call_args_list]
        self.assertEqual(checks[-3:], ["xcrun", "syspolicy_check", "spctl"])
        self.assertIn("verify", run.call_args_list[-1].args[-1].parts)
        delivery = self.root / "Delivery"
        self.assertEqual((delivery / release.ZIP).read_bytes(), b"private archive")
        digest = hashlib.sha256(b"private archive").hexdigest()
        self.assertEqual((delivery / "SHA256SUMS.txt").read_text(), f"{digest}  {release.ZIP}\n")


if __name__ == "__main__":
    unittest.main()
