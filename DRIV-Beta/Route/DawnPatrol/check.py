"""Run with the Python standard library to validate the packaged loop offline."""
import csv
import json
import math
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE = HERE.parent.parent
DATA = BASE/'Content/DrivData'


def read_points(path):
    with path.open(encoding='utf8') as f:
        return [tuple(map(float,row)) for row in csv.reader(f)]


def main(src):
    meta = json.loads(((src if (src/'dawn-patrol.json').exists() else HERE)/'dawn-patrol.json').read_text('utf8'))
    points = read_points(src/'dawn-patrol.csv')
    assert len(points) == 17780 and points[0] == points[-1]
    assert points[:969] == read_points(DATA/'ekeberg.csv')[770:1739]
    fork, merge, turn = [meta[k]//2 for k in ('shared_end','shared_return','roundabout')]
    assert points[merge:turn+1] == points[:fork+1][::-1]
    # Keep both 3.25 m verges and a two metre buffer outside the 4.84 m island.
    assert min(math.dist(p[:2],(-5592.483,5215.5352)) for p in points[turn:]) > 4.84+3.25+2.
    assert meta['length'] == 2*(len(points)-1) == 35558
    assert meta['roads'] == [[0,32798],[35468,35558]]
    dz = []
    last = None
    for p,q in zip(points,points[1:]+points[1:2]):
        assert len(p)==3 and all(map(math.isfinite,p))
        assert 1.96<math.dist(p[:2],q[:2])<2.04
        yaw = math.atan2(q[1]-p[1],q[0]-p[0])
        if last is not None:assert math.cos(yaw-last)>.935
        last = yaw
        dz.append(q[2]-p[2])
    assert max(map(abs,dz))<.33
    gain = sum(max(0.,d) for d in dz[:-1])
    assert round(gain,1) == meta['ascent'] == 560.9
    counts = Counter()
    names = set()
    spans = []
    wet = 0
    with (src/'dawn-patrol-scene.csv').open(encoding='utf8') as f:
        csvdata = csv.reader(f)
        assert list(map(int,next(csvdata))) == [35558,1,0,0,0,0]
        for row in csvdata:
            k = int(row[0])
            assert len(row)==(7 if k==0 else 9) and len(row[-1])<=50
            assert all(abs(float(v))<100000 for v in row[:8])
            counts[k]+=1
            if k==0:
                i = int(row[2])
                assert 2<=float(row[3])<=12 and i<len(points)
                if int(row[1]):spans.append([i*2,i*2])
                else:
                    assert i*2==spans[-1][1]+2
                    spans[-1][1]=i*2
            if k==19 and row[-1]=='7' and all(float(row[i])==0 for i in (3,5,6,7)):wet+=1
            if k==24:names.add(row[-1])
    assert spans == meta['roads'] and sum(counts.values())<300000
    assert counts[19]>180000 and wet>7000 and sum(counts[k]for k in (4,5,6,7))>2600
    assert {'OSLO DAWN PATROL','KOLBOTN','SVARTSKOG','INGIERSTRAND BAD','HVERVENBUKTA','DILDONISSEN'}<=names
    print(f"Oslo Dawn Patrol OK | {meta['length']} m | +{gain:.1f} m | {len(points)} stations | {len(names)} signs | {wet} sea tiles")


if __name__=='__main__':
    default = HERE if (HERE/'dawn-patrol.csv').exists() else DATA
    main(Path(sys.argv[1]) if len(sys.argv)>1 else default)
