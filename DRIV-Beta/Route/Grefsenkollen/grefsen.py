"""Generate the reusable Tåsen–Storo–Sinsen–Grefsenkollen road link.

Uses the Maridalen export of Oslo OSM (© OpenStreetMap contributors via
BBBike, ODbL 1.0) and Kartverket DTM (© Kartverket, CC BY 4.0).
Run python grefsen.py SOURCE after generating the common Ring 3 alignment.
SOURCE contains osm.json and dtm.tiff as described in ../Maridalen.
The motorway here is a closed virtual game circuit.
"""
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
DATA = HERE.parents[1] / 'Content' / 'DrivData'
sys.path.insert(0, str(HERE.parent / 'Maridalen'))
import roads

RING_JOIN = 11000
# A shared approach from Gressbanen ensures that the sampled station of the
# branch remains stable even on the long underground curve. Only store the
# new link from the branch, with a shared tangent and height across the join.
WAYPOINTS = [
    (258468, 6654034), (258242, 6652855), (257563, 6651526), (257491, 6651445),
    (258706, 6652228), (262104, 6653625), (264302, 6652782), (264579, 6651946),
    (265139, 6653336), (265793, 6654253),
]


def alignment(source):
    ways, _ = json.loads((source / 'osm.json').read_text('utf8'))
    graph = roads.graph_of(ways)
    nodes = list(graph)
    grid = np.array([roads.utm(*p) for p in nodes])
    stops = []
    for xy in WAYPOINTS:
        distance = np.sum((grid - xy)**2, axis=1)
        i = np.argmin(distance)
        if distance[i] > 4:
            raise ValueError(('OSM junction moved', xy, grid[i]))
        stops.append(nodes[i])
    edges = []
    for a, b in zip(stops, stops[1:]):
        edges.extend(roads.path_between(graph, a, b))
    terrain = np.array(Image.open(source / 'dtm.tiff'), float)
    assert terrain.shape == (2100, 1300)
    p, tags, tunnels = roads.geometry(edges, terrain, False)
    k = RING_JOIN // 2
    assert len(p) - k == 3950, 'OSM changed, review stations before replacing data'
    assert [(a, b) for a, b, name in tunnels if b > RING_JOIN] == [(10320, 11670), (13092, 13228)]
    return p[k:], tags[k:]


def finish_geometry(p, ring):
    k = RING_JOIN // 2
    # Pin the first road stations exactly. Fade out the previous link before
    # the exit to Nydalen. This link takes the main bore toward Storo.
    assert np.linalg.norm(p[0, :2] - ring[k, :2]) < .25
    w = np.clip((np.arange(270) - 80) / 180., 0., 1.)
    p[:270] += (1 - w*w*(3 - 2*w))[:, None] * (ring[k:k+270] - p[:270])
    # The 10 m DTM grid mixes bridges, cuttings and nearby tramways. Blend
    # deck approaches through the Storo underpass and Sinsen interchange.
    s = np.arange(len(p))*2
    h = p[:, 2].copy()
    for a, b, z in ((2040, 2240, [(2110, 110.8), (2170, 110.)]),
                    (2700, 3050, [(2790, 111.9), (2940, 111.2)]),
                    (3070, 3440, [(3130, 112.7), (3200, 112.8), (3260, 111.6), (3380, 106.4)])):
        knots = [(a, h[a//2]), *z, (b, h[b//2])]
        h[a//2:b//2] = np.interp(s[a//2:b//2], *zip(*knots))
    # Smooth terrain noise along the rock cut and retain the short steeper
    # climbing sections. Do not soften or alter the Ring 3 seam.
    g = roads.smooth(h, 10.)
    g2 = roads.smooth(h, 15.)
    weight = np.clip((s - 4760) / 160, 0., 1.)
    p[:, 2] += np.clip((s-480)/120., 0., 1.) * (g + weight * (g2-g) - p[:, 2])
    return p


def describe(p, tags):
    # Width and flag meanings are shared with Maridalen.scene. The Sinsen
    # interchange is a single raised roundabout with unpainted transitions.
    total = 2 * (len(p)-1)
    meta = dict(roads=[[0, total]], length=total, motorway=[0, 2870],
                speeds=[[2*a, 2*b, v] for a, b, v in roads.runs([t.get('maxspeed') for t in tags]) if v],
                ascent=round(float(np.maximum(np.diff(p[:, 2]), 0.).sum()), 1))
    widths = np.zeros(len(p))
    flags = np.zeros(len(p), int)
    types = {'trunk': (4.1, 1024 | 12), 'trunk_link': (3.58, 12),
             'tertiary': (3.31, 32), 'unclassified': (2.98, 16)}
    for i, t in enumerate(tags):
        widths[i], flags[i] = types[t['highway']]
        if t.get('tunnel') == 'yes':
            flags[i] |= 2048
    for start, end in ((3072, 3250), (3420, 3460), (5004, 5032), (5986, 6010), (7858, 7900)):
        flags[start//2:end//2] = 256

    widths[3929:] = 3.58
    meta.update(
        ring3_join=RING_JOIN, tunnels=[[0,670,'Tåsentunnelen'],[2092,2228,'Storoveien']],
        marks=[[0, 'Tåsentunnelen'], [696, 'Nydalen'], [1882, 'Storo'], [3084, 'Sinsenkrysset'],
               [3360, 'Muselunden'], [3444, 'Kjelsåsveien'], [3980, 'Nordre Åsen'],
               [5018, 'Grefsenkollveien'], [7898, 'Grefsenkollen']],
        sections=[[a*2, b*2, w, f] for a, b, (w, f) in roads.runs(list(zip(widths.tolist(), flags.tolist())))]
    )
    return meta


def check(p, ring, meta):
    assert meta['length'] == 7898 and meta['motorway'] == [0, 2870]
    assert np.all(np.isfinite(p)) and np.allclose(p[:3], ring[5500:5503], atol=.0001, rtol=0)
    steps = np.linalg.norm(np.diff(p[:, :2], axis=0), axis=1)
    assert 1.9 < np.min(steps) and np.max(steps) < 2.1
    grades = np.diff(p[:, 2]) / steps
    assert np.max(np.abs(grades)) < .14
    assert np.linalg.norm(roads.glob(p[-1, :2]) - WAYPOINTS[-1]) < 3
    assert 370 < p[-1, 2] < 378
    print(meta['length'], meta['ascent'], 'm, grades %.1f%% to %.1f%%' % (100*min(grades), 100*max(grades)))


if __name__ == '__main__':
    p, tags = alignment(Path(sys.argv[1]))
    ring = np.loadtxt(DATA / 'ring3.csv', delimiter=',')
    finish_geometry(p, ring)
    meta = describe(p, tags)
    check(p, ring, meta)
    np.savetxt(DATA / 'grefsen.csv', p, fmt='%.4f', delimiter=',')
    (HERE / 'grefsen.json').write_text(json.dumps(meta, ensure_ascii=False, indent=1)+'\n', 'utf8')
