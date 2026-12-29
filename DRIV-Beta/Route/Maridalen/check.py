"""Check the bundled routes, or pass a staging folder with both CSV and JSON files."""
import csv
import json
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = HERE.parents[1] / "Content" / "DrivData"
TUNNELS = [[4798, 4840, "Husebybakken"], [6478, 6972, "Smestadtunnelen"],
           [10320, 11642, "Tåsentunnelen"]]


def profile(path):
    with path.open(encoding="utf8") as f:
        return [tuple(map(float, row)) for row in csv.reader(f)]


def check(name, length, climb, data, metadata):
    loop = name == "maridalen"
    points = profile(data / (name + ".csv"))
    meta = json.loads((metadata / (name + ".json")).read_text("utf8"))
    assert (len(points) - 1) * 2 == length == meta["length"], name
    assert all(len(p) == 3 and all(map(math.isfinite, p)) for p in points), name
    measured = gain = 0.
    for i, (a, b) in enumerate(zip(points, points[1:])):
        step = math.dist(a[:2], b[:2])
        assert 1.7 < step < 2.3 and abs(a[2] - b[2]) < .5, (name, 2*i, a, b)
        measured += step
        gain += max(0., b[2] - a[2])
    assert abs(measured - length) < 2 and round(gain, 1) == climb == meta["ascent"], name

    motorway = [] if loop else [5020, 11568]
    tunnels = [] if loop else TUNNELS
    assert meta["motorway"] == motorway and meta["tunnels"] == tunnels, name
    # Shared out-and-back stretches have only one physical road in the scene.
    roads = [(s, s == a) for a, b in meta["roads"] for s in range(a, b+1, 2)]
    landmarks = []
    seen = 0
    with (data / (name + "-scene.csv")).open(encoding="utf8") as f:
        rows = csv.reader(f)
        assert list(map(int, next(rows))) == [length, int(loop), *(motorway or [0, 0]), 0, 0]
        for row in rows:
            if row[0] == "30":
                landmarks.append(row[8])
            if row[0] != "0":
                continue
            s, flags = 2 * int(row[2]), int(row[4])
            assert (s, int(row[1])) == roads[seen] and 0 <= s <= length, (name, s)
            assert 2 <= float(row[3]) <= 12, (name, s)
            # The mesh includes both endpoints of each tagged interval.
            assert bool(flags & 1024) == (not loop and 5020 <= s <= 11568), (name, s)
            assert bool(flags & 2048) == any(a <= s <= b for a, b, _ in tunnels), (name, s)
            seen += 1
        assert seen == len(roads) and 100 <= rows.line_num <= 300000, name
    expected = ["CHAPEL", "HAMMEREN", "MUSEUM", "RUIN"] if loop else ["MUSEUM", "STADIUM"]
    assert sorted(landmarks) == expected, landmarks
    print(f"{name}: {length} m, +{gain:.1f} m, {seen} road samples, {len(tunnels)} tunnels")
    return points


def passing_lane(path):
    """Check the swept trailer at two-metre stations, including the tightest Ring 3 curves."""
    def step(a, b, scale):
        x, y = a[:2]
        return x + scale * b[0], y + scale * b[1]

    def normal(a, b):
        x, y = step(b, a, -1.)
        d = math.hypot(x, y)
        return -y/d, x/d

    def track(k):
        return step(path[k], normal(path[k-1], path[k+1]), -1.95)

    def advance(a, b, d):
        x, y = normal(a, b)
        return y*d, -x*d

    # Same pivot, axle and trailer corners as MoveFleet in RingTraffic.inl.
    for k in range(2520, 5775):
        cab = track(k)
        pin = step(cab, advance(track(k-1), track(k+1), -1.58), 1.)
        bogie = step(track(k-5), step(track(k-6), track(k-5), -1.), .05)
        for length in (-11.1, -6., 1.47):
            centre = step(pin, advance(bogie, pin, length), 1.)
            corner = step(centre, normal(bogie, pin), 1.30)
            i = k + round((length - 1.58) / 2.)
            offset = sum(x*y for x, y in zip(step(corner, path[i], -1.), normal(path[i-1], path[i+1])))
            assert offset < -.35, ("Trailer drifts into right lane", 2*k, offset)


if __name__ == "__main__":
    if not __debug__ or len(sys.argv) > 2:
        sys.exit("Use python check.py [staging-folder] without -O")
    data, metadata = (DATA, HERE) if len(sys.argv) == 1 else (Path(sys.argv[1]),) * 2
    link = check("ring3", 14218, 213.1, data, metadata)
    passing_lane(link)
    lap = check("maridalen", 17702, 261.1, data, metadata)
    assert link[0] == profile(DATA / "sorkedalen.csv")[22836 // 2] == (0., 0., 139.5)
    assert link[-2:] == lap[-2:] and lap[-1] == lap[0]
    assert math.dist(lap[-2][:2], lap[1][:2]) > 3.96, "Abrupt turn at the museum"
    for upper, lower in [(5058, 4822), (11852, 11598)]:
        assert link[upper // 2][2] - link[lower // 2][2] > 7.5, (upper, lower)
    print("PASS Gressbanen, museum approach, closed loop and grade separation")
