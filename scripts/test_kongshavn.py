"""Offline regression checks for the Kongshavn reference pass."""
import contextlib
import csv
import io
import unittest

import check_kongshavn as pilot


class SchoolPass(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = pilot.measure()
        with (pilot.WORLD / "Content/DrivData/kongsveien.csv").open(encoding="utf-8-sig") as stream:
            cls.points = [tuple(map(float, row)) for row in csv.reader(stream)]

    def check(self, rows):
        with contextlib.redirect_stdout(io.StringIO()):
            return pilot.check(rows, self.points)

    def test_reference(self):
        margins = self.check(self.rows)
        for side, expected in [("up", 77.04), ("return", 4.04)]:
            distance, station = margins[side]
            self.assertEqual(station, 2384)
            self.assertAlmostEqual(distance, expected, places=2)
        for station, gate in [(2100, 560), (2292, 752), (2500, 960)]:
            self.assertEqual(self.rows[station // 2][1], gate)

    def test_checks_narrow_side_of_join(self):
        rows = self.rows.copy()
        # At 2384 m, 340 cm would fit the new 390 cm half but miss the previous 335 cm.
        rows[1192] = (*rows[1192][:-1], 340)
        with self.assertRaisesRegex(ValueError, "2384 m .*return"):
            self.check(rows)

    def test_reports_unexpected_width_change(self):
        rows = self.rows.copy()
        rows[1100] = (*rows[1100][:3], 260, *rows[1100][4:])
        with self.assertRaisesRegex(ValueError, "2200"):
            self.check(rows)

    def test_rejects_missing_station(self):
        with self.assertRaisesRegex(ValueError, "spacing"):
            self.check(self.rows[:-1])
