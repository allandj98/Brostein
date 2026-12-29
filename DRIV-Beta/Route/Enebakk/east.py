"""Complete the gap between the two edges of the Oslo extract, in metres."""
import csv
import json
import math
from collections import Counter, defaultdict

import cv2
import numpy as np

from course import CACHE, OUTPUT, scene
from roadside import locate, r

START, END = 35290, 61884
LAND = {'forest': 1, 'wood': 1, 'farmland': 3, 'meadow': 4, 'grass': 5,
        'residential': 8, 'farmyard': 8, 'industrial': 9, 'retail': 9, 'commercial': 9}


def building(tags, area, seed):
    kind = tags['building']
    if kind in ('ruins', 'construction', 'roof', 'greenhouse', 'container', 'no'):
        return
    if kind in ('barn', 'stable', 'farm_auxiliary', 'cowshed'):
        k, height = 5, 6.9
    elif kind in ('garages', 'garage', 'shed', 'hut', 'boathouse', 'service'):
        k, height = 7, 2.85
    elif kind in ('apartments', 'retail', 'school', 'civic', 'warehouse', 'office',
                  'industrial', 'sports_centre', 'commercial', 'kindergarten') or area > 470:
        k, height = 6, 10.25 if kind == 'apartments' else 6.7
    else:
        k, height = 4, 3.35 if kind == 'cabin' or area < 68 else 5.35
    z = tags.get('height', '').removesuffix(' m')
    levels = tags.get('building:levels', '')
    if z.replace('.', '', 1).isdigit():
        height = float(z)
    elif levels.isdigit():
        height = float(levels)*3.02
    else:
        height += (seed % 41 - 20)*.025
    return k, min(24., max(2.4, height))


def map_features():
    # The cover raster influences colour and vegetation only. Preserve all
    # original DTM vertices, including the triangles at the road shoulder.
    path = r[START//2:END//2, :2]
    origin = path.min(axis=0) - 420.
    extent = (path.max(axis=0) + 420. - origin)/4.
    cover = np.zeros(np.ceil(extent[::-1]).astype(int), np.uint8)

    def pixel(points):
        return np.rint((np.asarray(points)-origin)/4.).astype(np.int32)

    def land(x, y):
        i, j = round((x-origin[0])/4.), round((y-origin[1])/4.)
        return int(cover[j, i]) if 0 <= j < cover.shape[0] and 0 <= i < cover.shape[1] else 0

    plots, polygons = [], []
    with (CACHE/'akershus.jsonl').open(encoding='utf8') as source:
        for line in source:
            ref, tags, pts = json.loads(line)
            if len(pts) < 4 or pts[0] != pts[-1]:
                continue
            if 'building' in tags:
                x, y, l, w, a = scene.rectangle([scene.loc(q) for q in pts])
                if l > 87 or w < 2.9 or l*w < 20:
                    continue
                hit = locate(x, y, 2)
                if not hit or not START <= hit[0] < END or not 10.5 <= abs(hit[1]) <= 180:
                    continue
                kind = building(tags, l*w, int(ref[1:]))
                if not kind or (kind[0] == 7 and abs(hit[1]) > 58):
                    continue
                plots.append((kind[0] == 7, abs(hit[1]), ref, x, y, a, l*.94, w*.94, *kind))
            elif code := LAND.get(tags.get('landuse') or tags.get('natural')):
                poly = pixel([scene.loc(q) for q in pts])
                polygons.append((cv2.contourArea(poly), code, poly))
    for _, code, poly in sorted(polygons, key=lambda p: -p[0]):
        cv2.fillPoly(cover, [poly], code)
    return sorted(plots), land


def apply(rows):
    plots, land = map_features()
    tiles, lots = {}, defaultdict(list)
    counts = Counter()

    def reserve(x, y, a, length, width):
        box = ((x, y), (length, width), math.degrees(a))
        for i in range(int(x//100)-1, int(x//100)+2):
            for j in range(int(y//100)-1, int(y//100)+2):
                lots[i, j].append(box)

    def occupied(x, y, a, length, width):
        box = ((x, y), (length, width), math.degrees(a))
        return any(cv2.rotatedRectangleIntersection(box, q)[0] for q in lots[int(x//100), int(y//100)])

    # The landmark renderer uses front-facing axes. Its extent along the
    # yaw axis is the second dimension, unlike a generic building.
    with (OUTPUT/'oslo-places.csv').open(encoding='utf8') as source:
        for row in csv.reader(source):
            x, y, _, a, l, w = map(float, row[1:7])
            reserve(x, y, a, w+1., l+1.)
    for i, line in enumerate(rows):
        if line.startswith('19,'):
            _, x, y, a, size, b, d, e, k = line.split(',')
            x, y, size, k = int(x), int(y), int(size), int(k)
            tiles[x, y, size] = float(a), float(b), float(d), float(e), k
            cx, cy = x+size/2, y+size/2
            if size <= 32 and k != 7 and (colour := land(cx, cy)) and colour != k:
                hit = locate(cx, cy, 2)
                if hit and START <= hit[0] < END and abs(hit[1]) < 260:
                    rows[i] = line.rsplit(',', 1)[0]+','+str(colour)
                    counts['cover'] += 1
        elif line.startswith(('4,', '5,', '6,', '7,')):
            x, y, _, a, l, w = map(float, line.split(',')[1:7])
            reserve(x, y, a, l, w)

    def ground(x, y):
        for size in (8, 16, 32, 64, 128):
            x0, y0 = int(x//size)*size, int(y//size)*size
            if tile := tiles.get((x0, y0, size)):
                a, b, d, e, k = tile
                if k == 7:
                    return None
                u, v = (x-x0)/size, (y-y0)/size
                return a+u*(b-a)+v*(d-b) if u > v else a+v*(e-a)+u*(d-e)
        return None

    homes = []
    for _, gap, ref, x, y, a, l, w, kind, h in plots:
        if occupied(x, y, a, l+.45, w+.45):
            continue
        axes = np.array([[math.cos(a), -math.sin(a)], [math.sin(a), math.cos(a)]])
        half = np.array([l, w])*.5
        if gap < np.linalg.norm(half)+10.:
            # Check every nearby part of the course, including bends.
            delta = r[:, :2]-[x, y]
            near = delta[(abs(delta) < 100).all(axis=1)] @ axes
            if np.min(np.linalg.norm(np.maximum(abs(near)-half, 0.), axis=1)) < 9.5:
                continue
        corners = np.array([[1, 1], [1, -1], [-1, -1], [-1, 1], [0, 0]])*half
        heights = [ground(*q) for q in corners @ axes.T + [x, y]]
        if None in heights or np.ptp(heights) > min(6.4, h*1.12):
            continue
        z = .55*heights[-1] + .45*max(heights) - .11
        homes.append(f'{kind},{x:.3f},{y:.3f},{z:.3f},{a:.4f},{l:.3f},{w:.3f},{h:.3f},-')
        reserve(x, y, a, l+.35, w+.35)
        counts[kind] += 1

    clean = []
    for line in rows:
        if line.startswith(('1,', '2,', '3,')):
            row = line.split(',')
            x, y, radius = map(float, (row[1], row[2], row[6]))
            hit = locate(x, y, 2) if (int(x//100), int(y//100)) in lots or land(x, y) else None
            if hit and START <= hit[0] < END and abs(hit[1]) <= 230:
                if occupied(x, y, 0., radius*1.7, radius*1.7) or (
                        land(x, y) in (3, 4, 9) and abs(hit[1]) > 19):
                    counts['removed trees'] += 1
                    continue
        clean.append(line)
    print('Akershus:', len(homes), 'buildings', counts, flush=True)
    return clean + homes


if __name__ == '__main__':
    import sys
    from pathlib import Path
    src = Path(sys.argv[1])
    dst = OUTPUT/'enebakk-scene.csv'
    output = apply(src.read_text(encoding='utf8').splitlines())
    dst.write_text('\n'.join(output)+'\n', encoding='utf8', newline='\n')
