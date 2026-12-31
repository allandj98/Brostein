import os
from unittest.mock import patch
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from credits import credits


class CreditsTests(unittest.TestCase):
    def test_packaged_routes_and_runtime(self):
        repo = Path(__file__).resolve().parents[3]
        with tempfile.TemporaryDirectory() as root:
            game = Path(root)
            notices = game / "Contents/UE/NOTICES.txt"
            notices.parent.mkdir(parents=True)
            notices.write_text("TEST RUNTIME NOTICE", encoding="utf-8")
            text = credits(repo, game)
            for name in ("OpenStreetMap", "ODbL", "Kartverket", "Statens vegvesen",
                         "Copernicus", "Unreal® Engine", "TEST RUNTIME NOTICE",
                         "Kopparen", "Enebakk", "Torrox", "Sørkedalen", "Kongsveien"):
                self.assertIn(name, text)
            for name in ("DRIV-Unreal.exe", "Windows progress", "coming soon", "Calpe", "Vlaanderen"):
                self.assertNotIn(name, text)
            belgian = credits(repo, game, flanders=True)
            self.assertIn("Ronde van Vlaanderen", belgian)
            self.assertNotIn("Calpe", belgian)
            with patch.dict(os.environ, {"BROSTEIN_FULL_CATALOG": "1"}):
                full = credits(repo, game)
                for label in ("Calpe", "Vlaanderen", "Oslo i DRIV", "Geodata og veivalg i DRIV Frankrike"):
                    self.assertIn(label, full)
            notices.write_text("", encoding="utf-8")
            with self.assertRaises(ValueError):
                credits(repo, game)


if __name__ == "__main__":
    unittest.main()
