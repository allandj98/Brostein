import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import bundle_paths as paths


class BundlePaths(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name).resolve()
        self.game = self.root / "DrivOslo.app/Contents/MacOS/DrivOslo"
        self.game.parent.mkdir(parents=True)
        self.search = ["@executable_path/", "@loader_path/../../../", "/opt/ue with spaces"]
        self.link = "@rpath/libonnxruntime.1.24.3.dylib"
        self.alias = self.game.with_name("libonnxruntime.1.24.dylib")

    def edits(self, name):
        with patch.object(paths, "inspect", return_value=(self.search, [name])):
            return paths.changes(self.game)

    def test_external_search_is_removed(self):
        self.assertEqual(self.edits("/usr/lib/libSystem.B.dylib"),
                         ["-delete_rpath", self.search[1], "-delete_rpath", self.search[2]])

    def test_external_file_is_not_a_dependency(self):
        outside = self.root / "outside.dylib"
        outside.touch()
        self.game.with_name("libtest.dylib").symlink_to(outside)
        with self.assertRaises(ValueError):
            self.edits("@rpath/libtest.dylib")

    def test_only_matching_install_name_is_accepted(self):
        self.alias.touch()
        with patch.object(paths.subprocess, "check_output", return_value="wrong version"):
            with self.assertRaises(ValueError):
                self.edits(self.link)
        with patch.object(paths.subprocess, "check_output", return_value=self.link):
            self.assertEqual(self.edits(self.link)[-3:], ["-change", self.link, "@rpath/" + self.alias.name])


if __name__ == "__main__":
    unittest.main()
