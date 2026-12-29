"""Offline regression tests for the shipped Oslo lines. --rebake adds a NumPy comparison."""
import csv
import json
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = HERE.parents[1] / "Content" / "DrivData"


def read(name):
    with (DATA / (name + ".csv")).open(encoding="utf8") as stream:
        return [tuple(map(float, row)) for row in csv.reader(stream)]


def profile(name, length, climb, peaks=()):
    points = read(name)
    assert 2 * (len(points) - 1) == length, name
    gain = 0.
    for i, p in enumerate(points):
        assert len(p) == 3 and all(map(math.isfinite, p)), (name, 2*i)
        if i:
            previous = points[i-1]
            step = math.dist(p[:2], previous[:2])
            dz = p[2] - previous[2]
            assert .65 < step < 3.5 and abs(dz) < .5, (name, 2*i, step, dz)
            assert abs(dz) / step < .20, (name, "grade", 2*i)
            gain += max(dz, 0.)
    assert round(gain, 1) == climb, (name, gain)
    for station, altitude in peaks:
        assert abs(points[station//2][2] - altitude) < .1, (name, station)
    print(f"{name}: {length} m, +{gain:.1f} m")
    return points


def scene(name, directory, path):
    meta = json.loads((HERE.parent / directory / (name + ".json")).read_text("utf8"))
    assert meta["length"] == 2 * (len(path) - 1)
    roads = [(i, i == a) for a, b in meta["roads"] for i in range(a, b+1, 2)]
    seen, landmarks = 0, []
    with (DATA / (name + "-scene.csv")).open(encoding="utf8") as stream:
        rows = csv.reader(stream)
        assert list(map(int, next(rows))) == [meta["length"], 0, *(meta["motorway"] or [0, 0]), 0, 0]
        for row in rows:
            assert len(row) == (7 if row[0] == "0" else 9), (name, rows.line_num)
            if row[0] == "30":
                landmarks.append(row[8])
            if row[0] != "0":
                continue
            station, flags = int(row[2])*2, int(row[4])
            assert (station, int(row[1])) == roads[seen] and 2 <= float(row[3]) <= 12
            assert bool(flags & 1024) == (name == "grefsen" and station <= 2870), station
            assert bool(flags & 2048) == any(a <= station <= b for a, b, _ in meta["tunnels"]), station
            seen += 1
        assert seen == len(roads) and 100 < rows.line_num <= 300000
    if name == "grefsen":
        assert sorted(landmarks) == ["PITCH"] * 5 + ["SPORTSSTUE"]
        assert meta["ring3_join"] == 11000
        assert [span[:2] for span in meta["tunnels"]] == [[0, 670], [2092, 2228]]
    else:
        assert meta["grefsen_join"] == 3300 and meta["roads"] == [[0, 3564], [5538, 16720]]


def right_lane(line, start, road, first, last, distance):
    """Check lateral offset to the right in either direction of travel."""
    direction = 1 if last > first else -1
    for i in range(2, abs(last-first), 2):
        j = (first + direction*i)//2
        a, b = road[j-direction], road[j+direction]
        p, q = line[(start+i)//2], road[j]
        x, y = b[0]-a[0], b[1]-a[1]
        offset = (x*(p[1]-q[1]) - y*(p[0]-q[0])) / math.hypot(x, y)
        assert abs(offset - distance) < .002 and abs(p[2]-q[2]) < .021, (start+i, offset)


def check():
    kings = profile("oslo-3-kings", 36074, 939.7, [(1304, 268.3), (10950, 530), (36074, 373.5)])
    back = profile("oslo-3-kings-retur", 21206, 267.7)
    special = profile("oslo-spesial", 56096, 1407.4,
                      [(3476, 109.3), (7248, 139.3), (21326, 373.5), (46244, 530), (56096, 268.3)])
    cool = profile("oslo-spesial-retur", 1304, 0.)
    gref = profile("grefsen", 7898, 294.3)
    ekeberg = profile("ekeberg", 16720, 390.8)
    ring, valley = read("ring3"), read("sorkedalen")
    scene("grefsen", "Grefsenkollen", gref)
    scene("ekeberg", "Ekeberg", ekeberg)
    assert valley[22836//2] == ring[0]
    assert ring[5500:5503] == gref[:3] and ekeberg[-5:] == gref[1646:1651]
    assert ekeberg[3564//2:5538//2+1] == ekeberg[1546//2:3520//2+1][::-1]

    # After the joining sample, the routes share every point up and down
    # Tryvann, from Sinsen to the lodge, and from there west to Gressbanen.
    assert kings[4938//2+1:17168//2+1] == special[40232//2+1:52462//2+1]
    assert kings[31468//2+1:] == special[16720//2+1:21326//2+1]
    assert back[:18906//2+1] == special[21326//2:40232//2+1]
    assert back[18926//2:] == special[52512//2:54792//2+1]
    assert kings[-1] == back[0] and special[-1] == cool[0]
    assert back[-1] == special[54792//2] and math.dist(cool[-1], kings[0]) < 3.1
    assert all(b[2] < a[2] for a, b in zip(cool, cool[1:]))
    for p in kings[-5:] + back[1:5]:
        assert abs(math.dist(p[:2], gref[-1][:2]) - 16/math.pi) < .001
    right_lane(kings, 0, valley, 17898, 22836, 1.52)
    right_lane(special, 0, ekeberg, 0, 16720, 1.52)
    cross = ring[:5500] + gref
    right_lane(kings, 22188, cross, 5020, 13870, 2.80)
    right_lane(back, 5156, cross, 13750, 5140, 13.07)
    right_lane(kings, 31468, gref, 3300, 7876, 1.52)
    right_lane(back, 30, gref, 7876, 3300, 1.52)

    if "--rebake" in sys.argv:
        import numpy as np
        import tours
        for name, lines in tours.bake().items():
            for suffix, line in zip(("", "-retur"), lines):
                np.testing.assert_allclose(read(name + suffix), line, atol=.000051, rtol=0)
        print("PASS regenerated lines at CSV precision")
    print("PASS Oslo profiles, scene stations, shared roads, right lanes, summit and returns")


if __name__ == "__main__":
    if not __debug__ or sys.argv[1:] not in ([], ["--rebake"]):
        sys.exit("Use python check.py [--rebake] without -O")
    check()
