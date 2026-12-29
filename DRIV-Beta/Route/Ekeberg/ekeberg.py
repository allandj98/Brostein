"""Operaen – Kongsveien – Ekebergveien – Sinsen, for the closed Oslo spesial circuit.

Usage: python ekeberg.py SOURCE. Supply osm.json (Maridalen scene.parse for
10.705..10.849 E and 59.865..59.957 N), dtm.tiff (UTM 33, 260000,6644000,
269000,6655000, 10 m). Generate grefsen.csv first.
© OpenStreetMap contributors via BBBike, ODbL 1.0. © Kartverket DTM CC BY 4.0.
The opening and Ekeberg climb come from DRIV-Kongsveien/Route/DRIV-Kongsveien.gpx.
"""
from pathlib import Path
import json
import re
import sys

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
DATA = HERE.parents[1] / 'Content' / 'DrivData'
sys.path.insert(0, str(HERE.parent / 'Maridalen'))
from roads import chain, graph_of, local, path_between, runs, sample, smooth, utm

JOIN = 3300
STOPS = [(10.7837042, 59.8872468), (10.8093307, 59.8914439), (10.8042992, 59.8950897),
         (10.7942574, 59.9007464), (10.7799299, 59.907218), (10.7853455, 59.937464),
         (10.7831095, 59.9390845)]


def spaced(points):
    distance = chain(points)[-1]
    return sample(points, np.linspace(0, distance, round(distance / 2) + 1))


def turn(p, direction):
    # Three tangent arcs as at Skansebakken. Keep the deck level at the
    # turnaround, shortly after the original Sportsplassen timing gate.
    u = direction[:2] / np.linalg.norm(direction[:2])
    v = np.array([-u[1], u[0]])
    theta = np.linspace(0, np.pi / 3, 25)
    phi = np.linspace(np.pi / 3, -4 * np.pi / 3, 125)
    entry = np.c_[np.sin(theta), 1 - np.cos(theta)]
    circle = np.c_[np.sqrt(3) - np.sin(phi), np.cos(phi)]
    shape = np.vstack((entry, circle, entry[::-1] * [1, -1]))
    xy = p[:2] + (44 / chain(shape)[-1]) * (shape[:, :1] * u + shape[:, 1:] * v)
    return spaced(np.c_[xy, np.full(len(xy), p[2])])


def opening():
    source = HERE.parents[2] / 'DRIV-Kongsveien' / 'Route' / 'DRIV-Kongsveien.gpx'
    track = re.findall(r'lat="(.*?)" lon="(.*?)"><ele>(.*?)</ele>', source.read_text('utf8'))
    assert len(track) == 4483
    p = np.array([(*utm(float(x), float(y)), float(z)) for y, x, z in track])
    # Share one continuous deck for the ascent and descent. The section
    # travelling south on the old descent now climbs to Ekebergsletta.
    a = spaced(p[:1761])
    bulb = turn(a[-1], a[-1] - a[-3])
    foot = int(np.argmin(np.linalg.norm(a[:, :2] - p[773, :2], axis=1)))
    descent = a[foot:][::-1]
    b = p[3706:2364:-1]
    # Right turn from Kongsveien into Konows gate by Oslo Hospital.
    controls = np.array([descent[-1], [263304.7, 6648112, 13.55],
                         [263319., 6648109.7, 13.2], b[0]])
    t = np.linspace(0, 1, 100)[:, None]
    bezier = spaced(np.hstack(((1-t)**3, 3*t*(1-t)**2, 3*t**2*(1-t), t**3)) @ controls)
    first = np.vstack((a, bulb[1:], descent[1:], bezier[1:-1], spaced(b)))
    marks = [[0, 'Operaen'], [int(2*np.argmin(np.linalg.norm(a[:, :2]-p[770,:2],axis=1))), 'Kongsveien'],
             [int(2*np.argmin(np.linalg.norm(a[:, :2]-p[1738,:2],axis=1))), 'Sportsplassen']]
    turn_exit = 2 * (len(a) + len(bulb) - 2)
    resume = turn_exit + 2 * (len(descent) - 1)
    marks.append([resume, 'Oslo Hospital'])
    for s, label in [(7248, 'Ekebergveien'), (6380, 'Valhallveien'), (5770, 'Ekebergsletta')]:
        i = np.argmin(np.linalg.norm(first[resume//2:, :2] - p[s//2, :2], axis=1))
        marks.append([resume + int(2*i), label])
    return first, marks, turn_exit, resume


def city_edges(src):
    cache = src / 'osm.json'
    if cache.exists():
        ways, _ = json.loads(cache.read_text('utf8'))
    else:
        from scene import read_osm
        ways, _ = read_osm(src, bounds=(10.705,59.865,10.849,59.957))
    # This route is a virtual closed circuit. Keep Enebakkveien's bicycle
    # links, including the short contraflow passages, off the E6 mainline.
    use = []
    for tags, ps in ways:
        group = tags.get('highway')
        if not group or group in ('motorway', 'motorway_link') or tags.get('name') == 'Europaveien':
            continue
        if tags.get('name') == 'Enebakkveien':
            if group == 'secondary':
                tags = dict(tags, oneway='no')
            elif group in ('cycleway', 'footway', 'service', 'residential'):
                tags = dict(tags, highway='residential', oneway='no')
        use.append((tags, ps))
    graph = graph_of(use)
    return [e for a, b in zip(STOPS, STOPS[1:]) for e in path_between(graph, a, b)]


def city(src, first, grefsen):
    edges = city_edges(src)
    # Extend at either end before smoothing. Keep fixed tangents where the
    # three parts meet, including the exit ramp from Sinsenkrysset.
    raw = np.vstack((first[-18:, :2], [utm(*a) for a, b, t in edges], utm(*edges[-1][1])))
    lengths = chain(raw)
    s = np.arange(int(lengths[-1]) + 1)
    curve = np.column_stack([smooth(v, 4.15) for v in sample(raw, s).T])
    start = int(np.argmin(np.linalg.norm(curve-first[-1, :2], axis=1)))
    finish = int(np.argmin(np.linalg.norm(local(curve)-grefsen[JOIN//2, :2], axis=1)))
    s2 = chain(curve)
    stations = np.linspace(s2[start], s2[finish], round((s2[finish]-s2[start])/2)+1)
    xy = sample(curve, stations)
    ids = np.searchsorted(lengths, np.interp(stations, s2, s), side='right') - 19
    tags = [edges[max(0, i)][2] for i in ids]
    terrain = np.array(Image.open(src/'dtm.tiff'), float)
    assert terrain.shape == (1100, 900)
    x, y = ((xy-[260000, 6655000])/[10., -10.] - .5).T
    i, j = x.astype(int), y.astype(int)
    assert i.min() >= 0 and i.max() < 899 and j.min() >= 0 and j.max() < 1099
    u, v = x-i, y-j
    z = (1-v)*((1-u)*terrain[j, i]+u*terrain[j, i+1]) + v*((1-u)*terrain[j+1, i]+u*terrain[j+1, i+1])
    for a, b, crossing in runs([t.get('bridge') == 'yes' for t in tags]):
        if crossing:
            lo, hi = a-10, b+10
            z[lo:hi+1] = np.linspace(z[lo], z[hi], hi-lo+1)
    z = smooth(z, 10.)
    p = np.c_[local(xy), z]
    p[0:16, :2] += np.linspace(1,0,16)[:,None] * (local(first[-1, :2])-p[0,:2])
    p[0:60, 2] += np.linspace(1,0,60) * (first[-1,2]-p[0,2])
    w = np.clip(np.linspace(0,1.3,40), 0, 1)
    p[-40:] += (w*w*(3-2*w))[:,None]*(grefsen[JOIN//2-39:JOIN//2+1]-p[-40:])
    return p, tags


def generate(src):
    first, marks, turn_exit, resume = opening()
    grefsen = np.loadtxt(DATA/'grefsen.csv', delimiter=',')
    p, tags = city(src, first, grefsen)
    out = np.vstack((np.c_[local(first[:-1,:2]), first[:-1,2]], p))
    length = 2*(len(out)-1)
    depart = 2*(len(first)-1)
    spans = [[0, turn_exit], [resume, length]]
    widths = np.full(len(out), 3.52)
    flags = np.full(len(out), 33, int)
    speeds = []
    for a,b,group in runs([t.get('name') for t in tags]):
        if group in ('Erlandstuveien','Ryenkrysset','Galgeberg','Carl Berners plass','Sinsenkrysset'):
            marks.append([depart+a*2, group])

    for a,b,limit in runs([t.get('maxspeed') for t in tags]):
        if limit:
            speeds.append([depart+a*2,depart+b*2,limit])
    for i, t in enumerate(tags, depart//2):
        if t.get('highway') == 'residential':
            widths[i], flags[i] = 3.01, 32
        if t.get('highway') == 'tertiary':
            widths[i], flags[i] = 3.31, 32
        if t.get('junction') in ('circular','roundabout'):
            flags[i] = 256
        if t.get('highway') == 'trunk_link' and t.get('junction') != 'roundabout':
            widths[i], flags[i] = 3.58, 12
    a, b = marks[4][0], marks[5][0]
    widths[a//2:b//2], flags[a//2:b//2] = 3.01, 32
    for lo,hi in ((0,95),(1480,1570),(turn_exit-54, turn_exit+4),(resume,resume+38),(b-24,b+50),
                  (depart-25,depart+18),(length-168,length-48)):
        flags[lo//2:hi//2] = 256
    sections = [[a*2,b*2,w,f] for a,b,(w,f) in runs(list(zip(widths.tolist(),flags.tolist())))]
    meta = dict(grefsen_join=JOIN, motorway=[], tunnels=[], marks=marks, roads=spans,
                sections=sections, speeds=speeds, length=length,
                ascent=round(float(np.maximum(0,np.diff(out[:,2])).sum()),1))
    ds = np.linalg.norm(np.diff(out[:, :2],axis=0),axis=1)
    dz = np.diff(out[:,2])
    print('length',length,'ascent',meta['ascent'],'marks',marks,'spans',spans)
    print('steps',ds.min(),ds.max(),'grades',min(dz/ds),max(dz/ds))
    assert length == 16720 and spans == [[0,3564],[5538,16720]], 'Check new map before replacing pinned stations'
    assert np.max(np.abs(dz/ds)) < .20
    assert np.all(np.isfinite(out)) and ds.min()>1.7 and ds.max()<2.3
    assert np.max(np.abs(dz)) < .5
    assert np.allclose(out[-5:], grefsen[JOIN//2-4:JOIN//2+1], atol=.0001, rtol=0)
    descent = out[turn_exit//2:resume//2+1]
    uphill_end = (turn_exit - 44)//2 + 1
    assert np.array_equal(descent, out[uphill_end-len(descent):uphill_end][::-1])
    np.savetxt(DATA/'ekeberg.csv',out,delimiter=',',fmt='%.4f')
    (HERE/'ekeberg.json').write_text(json.dumps(meta,ensure_ascii=False,indent=1),'utf8')


if __name__ == '__main__':
    generate(Path(sys.argv[1]))
