"""Align the plotted Tryvann segment to the project's BRouter centreline.

Source https://veloviewer.com/segments/2264963, viewed 2026-12-26.
The public elevation plot and the unsimplified 3D grid are references, not
a Strava GPX. North/east are approximate offsets from the start in metres.
The raw rise column is for comparison. The gradient in each row describes
the following interval. It avoids sending raw elevation noise to a trainer.
"""
from bisect import bisect_right
import csv
from math import dist
from pathlib import Path

SOURCE = Path(__file__).with_name('segment-2264963.csv')
# Matched against the route bends. The line is longer than the
# segment, and the two distance scales drift slightly in the hairpins.
# (segment metres, game road station in metres)
KNOTS = [(0.,18.), (770.,785.), (1430.,1443.), (1680.,1686.),
         (2200.,2204.), (3040.,3040.), (3870.,3866.), (4120.,4116.),
         (4260.,4262.), (4580.,4580.), (4860.,4858.), (5140.,5140.),
         (5561.2,5558.)]

def read_reference():
    with SOURCE.open(encoding='ascii', newline='') as file:
        reader = csv.reader(file)
        next(reader)
        rows = [tuple(float(v) if v else None for v in line) for line in reader]
    if len(rows)!=161 or rows[-1][0]!=KNOTS[-1][0] or rows[-1][4] is not None:
        raise ValueError('Incomplete Tryvann segment')
    if any(b[0]<=a[0] or not -3<=a[4]<=13.5 for a,b in zip(rows,rows[1:])):
        raise ValueError('Check segment distances and grade units')
    return rows

def mapped(s, keys, values):
    i = max(0,min(len(keys)-2,bisect_right(keys,s)-1))
    return values[i]+(values[i+1]-values[i])*(s-keys[i])/(keys[i+1]-keys[i])

def profile(points, smooth):
    rows = read_reference()
    raw = [r[0] for r in rows]
    # Preserve the road's XY geometry, incl. denser points at the hairpins.
    seg, road = zip(*KNOTS)
    stations = [mapped(s,seg,road) for s in raw]
    errors = [dist((n+17.8,e-.3),points[round(d/2)][:2])
              for (_,n,e,_,_),d in zip(rows,stations)]
    if max(errors)>10 or sum(errors)/len(errors)>4:
        raise ValueError('Track no longer matches segment 2264963. Check timing marks.')
    heights=[0.]
    for a,b in zip(rows,rows[1:]):
        heights.append(heights[-1]+(b[0]-a[0])*a[4]/100.)
    if abs(heights[-1]-rows[-1][3])>.2:
        raise ValueError('Unexpected cumulative grade error')
    # Ease transitions over a few metres. Extend the first/last grade for
    # the short run-in and run-out, not counted by the segment timer.
    z=smooth([mapped(i*2,stations,heights) for i in range(len(points))],1.6)
    a,b=round(road[0]/2),round(road[-1]/2)
    gain=rows[-1][3]/(z[b]-z[a])
    return [(x,y,(z[i]-z[0])*gain) for i,(x,y,_) in enumerate(points)]
