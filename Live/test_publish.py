"""Offline release and pointer checks. No GitHub credentials required."""
import base64
from hashlib import sha256
import json
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import publish


class LiveTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.output = Path(temp.name)
        self.objects = self.output / "objects"
        self.objects.mkdir()
        self.source = self.head = "a" * 40
        self.run = 35_000_000_000
        self.assets = {}
        self.writes = []
        self.pointer = None
        self.fail = self.advance = False
        self.inputs = [self.make_file(data) for data in (b"road", b"park", b"road")]
        self.raw = json.dumps(dict(schema=1, sequence=self.run, source=self.source,
                                   files=self.inputs, routes=[dict(id="test")])).encode()
        (self.output / "live.json").write_bytes(self.raw)
        self.enterContext(patch.dict(os.environ, {
            "GITHUB_REPOSITORY": "allandj98/Brostein", "GITHUB_EVENT_NAME": "push",
            "GITHUB_REF": "refs/heads/driv-live", "GITHUB_SHA": self.source,
            "GITHUB_RUN_ID": str(self.run),
        }, clear=True))
        self.enterContext(patch.object(publish, "api", self.api))
        self.enterContext(patch.object(publish.subprocess, "run", side_effect=AssertionError))

    def make_file(self, data):
        digest = sha256(data).hexdigest()
        (self.objects / digest).write_bytes(data)
        return dict(sha256=digest, size=len(data))

    def old(self, sequence):
        data = json.dumps(dict(schema=1, sequence=sequence)).encode()
        self.pointer = dict(sha="b" * 40, content=base64.b64encode(data).decode())

    def api(self, path, *, binary=None, optional=False, put=None):
        if path == "releases/tags/driv-data-1":
            return dict(id=42, tag_name="driv-data-1", draft=False, prerelease=True)
        if path == "git/ref/heads/driv-live":
            return dict(object=dict(sha=self.head))
        if path == "contents/live.json?ref=driv-feed":
            self.assertTrue(optional)
            return self.pointer
        if path == "contents/live.json":
            self.writes.append(put)
            self.assertEqual(set(self.assets), {item["sha256"] for item in self.inputs})
            return dict(commit=dict(sha="d" * 40))
        if path.startswith("releases/42/assets?per_page=100&page="):
            start = 100 * (int(path.split("=")[-1]) - 1)
            return list(self.assets.values())[start:start + 100]
        self.assertTrue(path.startswith("releases/42/assets?name="))
        key = path.split("=")[-1]
        self.assertNotIn(key, self.assets)
        self.assertEqual(key, sha256(binary).hexdigest())
        if self.fail:
            raise ConnectionError("Simulated failure")
        if self.advance:
            self.head = "c" * 40
        self.assets[key] = dict(name=key, state="uploaded", size=len(binary), digest="sha256:" + key)
        return self.assets[key]

    def test_publish_once_after_verified_upload_then_reuse_assets(self):
        publish.publish(self.output)
        self.assertEqual(len(self.assets), 2)
        self.assertEqual(self.writes, [dict(
            message=f"DRIV live {self.run} {sha256(self.raw).hexdigest()}",
            branch="driv-feed", content=base64.b64encode(self.raw).decode())])
        self.old(self.run - 1)
        publish.publish(self.output)
        self.assertEqual(self.writes[1]["sha"], self.pointer["sha"])

    def test_skip_stale_run_and_duplicate(self):
        for sequence in [self.run, self.run + 100]:
            self.old(sequence)
            publish.publish(self.output)
        self.assertFalse(self.writes)

    def test_new_head_while_uploading(self):
        self.advance = True
        publish.publish(self.output)
        self.assertFalse(self.writes)

    def test_failed_upload_preserves_previous_pointer(self):
        self.old(1)
        self.fail = True
        with self.assertRaises(ConnectionError):
            publish.publish(self.output)
        self.assertFalse(self.writes)

    def test_verify_existing_assets_even_after_pagination(self):
        for i in range(211):
            self.assets[str(i)] = dict(name=str(i))
        target = self.inputs[0]["sha256"]
        self.assets[target] = dict(name=target, size=4, state="uploaded", digest="sha256:wrong")
        with self.assertRaises(ValueError):
            publish.publish(self.output)
        self.assertFalse(self.writes)

    def test_wrong_event_or_branch(self):
        for name, value in [("GITHUB_EVENT_NAME", "pull_request"),
                            ("GITHUB_REF", "refs/heads/main"),
                            ("GITHUB_REPOSITORY", "other/Brostein"),
                            ("GITHUB_REPOSITORY", "allandj98/DRIV")]:
            with patch.dict(os.environ, {name: value}), self.assertRaises(RuntimeError):
                publish.publish(self.output)
        self.assertFalse(self.assets or self.writes)

    def test_corruption_is_not_published(self):
        (self.objects / self.inputs[0]["sha256"]).write_bytes(b"broken")
        with self.assertRaises(ValueError):
            publish.publish(self.output)
        self.assertFalse(self.writes)


if __name__ == "__main__":
    unittest.main()
