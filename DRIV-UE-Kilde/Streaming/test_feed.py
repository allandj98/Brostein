"""Verify QA range, interrupted response, damage and network controls on loopback."""
from hashlib import sha256
from http.client import IncompleteRead
from pathlib import Path
from tempfile import TemporaryDirectory
from threading import Thread
from types import SimpleNamespace
from urllib.error import HTTPError
from urllib.request import Request, urlopen
import time
import unittest

from feed_server import Feed, ThreadingHTTPServer


class Origin(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.data = bytes(range(256)) * 1024
        self.digest = sha256(self.data).hexdigest()
        path = Path(tmp.name)
        public = path / 'Feed'
        public.mkdir()
        (public / self.digest).write_bytes(self.data)
        (public / 'catalog.json').write_text('{}')
        (public / 'private.txt').write_text('unpublished')
        self.control = path / 'control'
        self.server = ThreadingHTTPServer(('127.0.0.1', 0), Feed)
        self.server.settings = SimpleNamespace(root=public.resolve(), control=self.control, log=None)
        thread = Thread(target=self.server.serve_forever, daemon=True)
        thread.start()
        self.addCleanup(self.server.server_close)
        self.addCleanup(thread.join)
        self.addCleanup(self.server.shutdown)
        self.url = f'http://127.0.0.1:{self.server.server_port}/'

    def fetch(self, name=None, span=None):
        headers = {'Range': span} if span else {}
        req = Request(self.url + (name or self.digest), headers=headers)
        with urlopen(req, timeout=5) as response:
            return response.status, response.headers.get('Content-Range'), response.read()

    def test_range_after_network_failure(self):
        self.control.write_text('drop')
        with self.assertRaises(IncompleteRead) as caught:
            self.fetch()
        part = caught.exception.partial
        self.assertEqual(len(part), 65536)
        self.control.write_text('on')
        code, header, rest = self.fetch(span=f'bytes={len(part)}-')
        self.assertEqual((code, header), (206, 'bytes 65536-262143/262144'))
        self.assertEqual(sha256(part + rest).hexdigest(), self.digest)
        with self.assertRaises(HTTPError) as caught:
            self.fetch(span='bytes=300000-')
        self.assertEqual(caught.exception.code, 416)

    def test_outage_corruption_and_speed(self):
        self.control.write_text('off', encoding='utf-16')
        with self.assertRaises(HTTPError) as caught:
            self.fetch()
        self.assertEqual(caught.exception.code, 503)
        self.control.write_text('bad')
        self.assertNotEqual(sha256(self.fetch()[2]).hexdigest(), self.digest)
        self.control.write_text('65536')
        start = time.monotonic()
        self.assertEqual(self.fetch(span='bytes=0-32767')[2], self.data[:32768])
        self.assertGreaterEqual(time.monotonic() - start, .48)

    def test_publish_only_allowlisted_files(self):
        self.assertEqual(self.fetch('catalog.json')[2], b'{}')
        for name in ('', 'private.txt', '../control', '%2e%2e/control'):
            with self.subTest(path=name), self.assertRaises(HTTPError) as caught:
                self.fetch(name or '/')
            self.assertEqual(caught.exception.code, 404)


if __name__ == '__main__':
    unittest.main()
