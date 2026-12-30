"""Offline regression checks for the three Torrox riding lines. Standard library only."""

import csv
import gzip
import math
import struct
from pathlib import Path
import unittest


DATA = Path(__file__).resolve().parents[2] / "Content" / "DrivData"

# Distance along the lap in metres, WGS84 latitude and longitude of OSM nodes.
# Keep these independent of graph.py so projection or direction errors show up.
START = (0, 36.739388, -3.949834)  # Camping El Pino
EAST = (
    (3902, 36.741646, -3.915351),
    (6658, 36.747549, -3.886220),  # Nerja
    (12630, 36.790299, -3.895379),  # Frigiliana
    (21448, 36.781221, -3.934097),
)
WEST = (
    (6508, 36.740451, -3.999292),
    (15440, 36.772135, -4.037565),  # Algarrobo
    (21024, 36.797615, -4.012928),  # Sayalonga
    (28432, 36.827773, -3.978273),  # Cómpeta
    (34802, 36.803782, -3.962766),
)


class TorroxTest(unittest.TestCase):
    def test_el_pino(self):
        # The start straddles the west driveway. All three courses must leave
        # both it and the inbound lane open on the left, including after a lap.
        for route in ("frigiliana", "competa", "gran-vuelta"):
            name = "torrox-" + route
            with gzip.open(Path(__file__).parent / (name + ".bin.gz"), "rb") as f:
                magic, count, islands = struct.unpack("<4sII", f.read(12))
                self.assertEqual(magic, b"AXR3")
                road = f.read(count*4)
                self.assertEqual(len(f.read()), islands*20)
                for station in (-6, -4, -2, 0, 2, 4, 10, 12, 14):
                    self.assertEqual(road[4*((station//2)%count)+1], 4, (name, station))
            with (DATA / (name + ".csv")).open(encoding="utf8") as f:
                path = [tuple(map(float,r)) for r in csv.reader(f)]
            self.assertEqual(len(path), count+1)
            self.assertLess(path[560][2], path[0][2]-30)
            east = path[665][1]-path[560][1]
            self.assertGreater(east if route!="competa" else -east, 65)

    def check_lap(self, name, length, ascent, summit, markers):
        with (DATA / f"torrox-{name}.csv").open(encoding="utf-8", newline="") as stream:
            rows = [tuple(map(float, row)) for row in csv.reader(stream)]
        self.assertEqual((len(rows) - 1) * 2, length, "lap length (m)")
        self.assertEqual(rows[0], rows[-1], "start and finish must coincide in 3D")

        rise = 0.0
        for i, (x, y, z) in enumerate(rows):
            self.assertTrue(all(map(math.isfinite, (x, y, z))), f"bad coordinate at {2*i} m")
            if i:
                px, py, pz = rows[i-1]
                self.assertAlmostEqual(math.hypot(x-px, y-py), 2, delta=0.02, msg=f"step at {2*i} m")
                self.assertLess(abs(z-pz), 0.45, f"vertical jump at {2*i} m")
                rise += max(0, z-pz)
        self.assertEqual(round(rise), ascent, "positive elevation gain (m)")
        peak = max(range(len(rows)), key=lambda i: rows[i][2])
        self.assertEqual(peak * 2, summit[0], "summit position (m)")
        self.assertAlmostEqual(rows[peak][2], summit[1], delta=0.1, msg="summit altitude (m)")

        # A turn across the finish line must lead smoothly into the next lap.
        self.assertGreater(math.dist(rows[-2][:2], rows[1][:2]), 3.95, "kink at lap boundary")
        for station, lat, lon in (START, *markers):
            x, y, _ = rows[station // 2]
            error = math.hypot(x - (lat - 36.75)*110980, y - (lon + 3.95)*89300)
            self.assertLess(error, 5, f"missed ({lat}, {lon}) at {station} m")

    def test_frigiliana(self):
        self.check_lap("frigiliana", 30706, 700, (18620, 478.1), EAST)

    def test_competa(self):
        coast = (1820, 36.730551, -3.949756)
        self.check_lap("competa", 45952, 834, (29462, 639.4), (coast, *WEST))

    def test_gran_vuelta(self):
        stations = (33890, 40258, 47666, 53250, 62218)
        returning = [(s, lat, lon) for s, (_, lat, lon) in zip(stations, reversed(WEST))]
        self.check_lap("gran-vuelta", 68170, 1332, (39230, 639.4), (*EAST, *returning))


if __name__ == "__main__":
    unittest.main()
