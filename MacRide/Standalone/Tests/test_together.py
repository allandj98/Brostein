"""Packaging contract tests without external services or game assets."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from identity import install
from rooms_catalog import catalog


class TogetherTests(unittest.TestCase):
    def test_revision_and_missing_maps(self):
        file = dict(path="Norge/DrivData/tryvann.csv", sha256="a" * 64)
        route = dict(id="tryvann", depends=[])
        manifest = dict(routes=[route], files=[file])
        result = catalog(manifest, "127.0.0.1", 45670)["courses"]["tryvann"]
        self.assertTrue(result["version"])
        self.assertGreater(result["end"], 5558)
        self.assertEqual(result["lines"], {file["path"]: file["sha256"]})
        manifest["files"] = []
        with self.assertRaises(KeyError):
            catalog(manifest, "127.0.0.1", 45670)

    def test_host_and_port(self):
        for host, port in [("rooms.example.net", 443), ("10.0.0.12", 443),
                           ("rooms.example.net", 1024), ("127.0.0.1", 65535)]:
            result = catalog(dict(routes=[], files=[]), host, port)
            self.assertEqual((result["host"], result["port"]), (host, port))
        for host, port in [("https://example.net", 45670), ("one", 45670),
                           ("999.0.0.1", 443), ("rooms.example.net", 80),
                           ("rooms.example.net", 1023), ("rooms.example.net", 443.0),
                           ("127.0.0.1", 0), ("127.0.0.1", 65536)]:
            with self.assertRaises(ValueError):
                catalog({}, host, port)

    def test_no_account_by_default(self):
        with TemporaryDirectory() as work:
            folder = Path(work)
            install(folder, {})
            self.assertEqual(list(folder.iterdir()), [])

    def test_isolated_client_file(self):
        with TemporaryDirectory() as work:
            folder = Path(work)
            file = folder / "client.json"
            config = {"BROSTEIN_TEST_ACCOUNT": str(file)}
            data = dict(url="https://sandbox.test", publishable="sb_publishable_" + "x" * 16)
            file.write_text(json.dumps(data))
            with self.assertRaises(ValueError):
                install(folder, {"BROSTEIN_WEBSITE_CLIENT": str(file)})
            with self.assertRaises(ValueError):
                install(folder, {**config, "BROSTEIN_WEBSITE_CLIENT": str(file)})
            install(folder, config)
            self.assertEqual(json.loads((folder / "TestBackend.json").read_bytes()), data)
            self.assertFalse((folder / "WebsiteClient.json").exists())
            for invalid in [dict(url="https://test-prod.example.org"), dict(url="http://localhost"),
                            dict(token="private"), dict(publishable="wrong")]:
                file.write_text(json.dumps({**data, **invalid}))
                with self.assertRaises(ValueError):
                    install(folder, config)


if __name__ == "__main__":
    unittest.main()
