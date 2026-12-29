"""Offline checks of the exact runtime files used by the Windows build."""
import collections
import csv
from math import dist
from pathlib import Path

root = Path(__file__).resolve().parents[2] / "Content" / "DrivData"

def points(name):
    with (root / name).open(encoding="utf8") as f:
        return [tuple(map(float, row)) for row in csv.reader(f)]

course = points("sorkedalen.csv")
ascent = points("tryvann.csv")
assert len(course) == 14214
assert len(ascent) == 2796
for a, b in zip(course, course[1:]):
    assert 1.7 < dist(a[:2], b[:2]) < 2.30
    assert abs(a[2] - b[2]) < .5
assert round(sum(max(0, b[2] - a[2]) for a,b in zip(course,course[1:]))) == 708
for a, b in zip(course[-len(ascent):], ascent):
    assert a[:2] == b[:2] and abs(a[2] - b[2] - 139.5) < .0002

counts = collections.Counter()
speeds = set()
with (root / "sorkedalen-scene.csv").open(encoding="utf8") as f:
    rows = csv.reader(f)
    sk, camp, foot, top, back, begin = map(int, next(rows))
    assert [sk, camp, foot, top, back, begin] == [8848,17694,17898,19202,20506,22836]
    for row in rows:
        k = int(row[0])
        assert len(row) == (7 if k == 0 else 9)
        counts[k] += 1
        if k == 0 and 11404 <= int(row[2]) <= 11418:
            assert int(row[4]) == 256 and abs(course[int(row[2])][2] - 139.5) <= .037
        if k == 10:
            speeds.add(int(float(row[5])))
assert counts[8] == 48 and counts[9] == 56 and counts[22] >= 18
assert counts[19] > 200000 and sum(counts[k] for k in [1,2,3]) > 10000
assert {30,40,50,60} <= speeds
for i in range(0, sk - 60, 10):
    assert dist(course[i//2],course[(camp-i)//2]) < 4.
for i in range(foot + 30, top - 60, 8):
    assert dist(course[i//2],course[(back+foot-i)//2]) < 4.
print("PASS Bogstad, both returns, complete Tryvann path, landmarks, wildlife and signage")

# Both routes use these offsets. The timed portion ends before either lane.
lanes=points("tryvann-tarn.csv")
assert len(lanes)==424
up,down=lanes[:212],lanes[212:]
assert up[-1]==down[-1] and up[-1][2]==12.3
assert all(abs(dist(a[:2],b[:2])-2)<.03 for a,b in zip(up,up[1:]))
assert all(abs(dist(a[:2],b[:2])-2.974)<.03 for a,b in zip(down,down[1:]))
assert min(dist(a[:2],(390,-35)) for a in lanes)>15.9
assert min(p[1] for p in down)<-140
assert max(dist(up[0],(0,0,0)),dist(down[0],(0,0,0)))<1.54
assert sum((up[-1][i]-up[-2][i])*(down[-1][i]-down[-2][i]) for i in range(2))<-5.8
for path,metres,climbing in [(course,28848,721),(ascent,6012,392)]:
    assert 2*(len(path)+len(up)-2)==metres
    assert round(sum(max(0,b[2]-a[2]) for a,b in zip(path,path[1:]))+up[-1][2])==climbing
print("PASS Tryvann tower, continuous turn, west parking circuit, both course profiles")
