"""Bake one DRIV DMA1 mini-map for all three Ronde van Vlaanderen circuits.

python -B DRIV-Beta/Route/Flanders/map.py osm.jsonl
Requires NumPy, OpenCV, and an extract from HamarSpania/osm_extract.py.
By default read DRIV-Beta/Content/DrivData/rvv{blue,yellow,red}.csv.
Pass --gpx DIR for raw blue.gpx, yellow.gpx and red.gpx instead.
Cartography © OpenStreetMap contributors, ODbL (openstreetmap.org/copyright).
"""
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import json
import math
import struct
import sys
import xml.etree.ElementTree as ET
import zlib

import cv2
import numpy as np

ATLAS = Path(__file__).resolve().parents[1] / 'Atlas'
ROADS = Path(__file__).resolve().parents[2] / 'Content' / 'DrivData'
sys.path.insert(0, str(ATLAS))
from osm import _polygon, _line, _label
sys.path.pop(0)

# StreetAtlas composes four tiles, with the nearest lattice point as origin.
# Its two HUD widths are 600 and 5000 m. Leave room for rotation and hysteresis.
SPANS = (800, 6400)
SIZE = 512
SS = 2
PAD = 16
TILE = SIZE * SS
LABEL = ('place', 'lake', 'poi', 'roadname')
LOOPS = ('blue', 'yellow', 'red')
# Match the Oslo palette. Distinguish pasture and fields, historical buildings,
# cycleways, and the stone stretches of the classified road network.
FILL = dict(field=0xdce4ac, meadow=0xcbe2ac, urban=0xe9e7e1,
            industrial=0xddd9dd, park=0xb7daac, forest=0x95c5a2,
            sand=0xf5e4b6, water=0x82c9ed, land=0xe9ecdf, sport=0x83c5aa,
            parking=0xd2d5d9, building=0xb3b7ba, historic=0xa58f84)
LINE = dict(stream=(2, 0, 0x75bde3), river=(6, 3, 0x75bde3),
            path=(1, 0, 0xbcad90), rail=(3, 1, 0x999ca6),
            cycle=(2, 0, 0x91af94), street=(6, 1, 0xffffff),
            stones=(6, 1, 0xf9eddc), main=(10, 3, 0xfffcef),
            highway=(13, 5, 0xffd686))
CASED = ('street', 'stones', 'main', 'highway')
COBBLES = ('cobblestone', 'sett', 'unhewn_cobblestone', 'cobblestone:flattened')
RACE = {'Oude Kwaremont', 'Koppenberg', 'Paterberg', 'Taaienberg', 'Bosberg',
        'Paddestraat', 'Berendries', 'Eikenberg', 'Volkegemberg', 'Molenberg',
        'Muur van Geraardsbergen', 'Kapelmuur', 'Wannegem-Lede', 'Kwaremont'}


def project(lon, lat):
    # DRIV Flanders: positive X east, positive Y south.
    return ((lon - 3.60) * 70500., (50.84 - lat) * 111240.)


def routes(folder, gpx):
    result = {}
    for name in LOOPS:
        if gpx:
            track = ET.parse(gpx / (name + '.gpx'))
            pts = [project(float(p.get('lon')), float(p.get('lat')))
                   for p in track.iterfind('.//{*}trkpt')]
            if not pts:
                pts = [project(float(p.get('lon')), float(p.get('lat')))
                       for p in track.iterfind('.//{*}rtept')]
            path = np.asarray(pts)
        else:
            path = np.loadtxt(folder / ('rvv' + name + '.csv'), delimiter=',', usecols=(0, 1))
        if (len(path) < 20 or not np.isfinite(path).all() or
                np.max(np.abs(path)) > 50000 or np.max(np.abs(path[0])) > 3000):
            raise ValueError(f'{name}: wrong coordinates for the Flemish Ardennes')
        # Check all actual game stations. Cover long legs in lower-density GPX.
        if gpx:
            distance = np.r_[0., np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]
            sample = np.arange(0., distance[-1], 3.)
            path = np.column_stack([np.interp(sample, distance, v) for v in path.T])
        result[name] = path
    return result


def blocks(paths, margin):
    ids = set()
    for level, span in enumerate(SPANS):
        for xy in paths.values():
            # Include the quadrants a lane shift or GPX smoothing could select.
            # A two-cell band suffices without shipping a full rectangular map.
            for dx in (-margin, margin):
                for dy in (-margin, margin):
                    centers = np.floor((xy + [dx, dy]) / span + .5).astype(np.int32)
                    for i, j in set(map(tuple, centers.tolist())):
                        for a in (int(i)-1, int(i)):
                            for b in (int(j)-1, int(j)):
                                ids.add((level, a, b))
    return ids


def colour(rgb):
    return (rgb & 255, (rgb >> 8) & 255, rgb >> 16)


def add_name(tiles, kind, xy, name, wide=False):
    x, y = xy
    name = ' '.join(name.split())
    if not 1 < len(name) <= 32:
        return
    for level, span in enumerate(SPANS):
        if level and not wide and kind in ('poi', 'roadname'):
            continue
        key = (level, math.floor(x / span), math.floor(y / span))
        if key in tiles:
            tiles[key]['labels'].append((LABEL.index(kind), round(x, 1), round(y, 1), name))


def index(tiles, kind, points):
    x, y = zip(*points)
    left, right, low, high = min(x), max(x), min(y), max(y)
    width = max(right - left, high - low)
    shape = None
    for level, span in enumerate(SPANS):
        if level and ((kind in LINE and not LINE[kind][level]) or
                      (kind in FILL and width < (42 if kind == 'building' else 13))):
            continue
        pad = span * PAD / TILE
        for i in range(math.floor((left - pad)/span), math.floor((right + pad)/span)+1):
            for j in range(math.floor((low - pad)/span), math.floor((high + pad)/span)+1):
                tile = tiles.get((level, i, j))
                if tile is None:
                    continue
                if shape is None:
                    # One array shared by all affected tiles and scales.
                    shape = np.array(points, dtype=np.float32)
                tile[kind].append(shape)


def read_osm(source, tiles):
    stats = Counter()
    with source.open(encoding='utf-8') as src:
        for line in src:
            ident, t, coords, nodes = json.loads(line)
            if not coords:
                continue
            ring = len(coords) > 3 and nodes[0] == nodes[-1]
            area = _polygon(t) if ring else None
            if t.get('inner'):
                if area == 'water':
                    area = 'land'
                else:
                    continue
            way = _line(t) if len(coords) > 1 and not area else None
            name = t.get('name', '').strip()
            label = _label(t, area or way) if name else None
            if area == 'building' and (t.get('building') in ('church', 'chapel', 'cathedral') or
                                        t.get('historic') in ('castle', 'monastery')):
                area = 'historic'
            if area == 'field' and t.get('landuse') in ('meadow', 'orchard', 'vineyard'):
                area = 'meadow'
            if way == 'river' and t.get('waterway') == 'stream':
                way = 'stream'
            if way == 'path' and t.get('highway') == 'cycleway':
                way = 'cycle'
            if way == 'street' and t.get('surface') in COBBLES:
                way = 'stones'
            if name and (name in RACE or t.get('man_made') in ('windmill', 'watermill') or
                         t.get('shop') in ('bicycle', 'bakery') or t.get('amenity') == 'cafe' or
                         t.get('historic') in ('monument', 'wayside_shrine')):
                label = 'poi'
            if not (area or way or label):
                continue
            pts = [project(x, y) for x, y in coords]
            if label:
                if ring:
                    x, y = zip(*pts)
                    at = ((min(x)+max(x))*.5, (min(y)+max(y))*.5)
                else:
                    at = pts[len(pts)//2]
                add_name(tiles, label, at, name, name in RACE)
            if area or way:
                index(tiles, area or way, pts)
                stats[area or way] += 1
    if not stats['street'] or not stats['building'] or not stats['water']:
        raise ValueError('Incomplete OpenStreetMap extract')
    print('Indexed', sum(stats.values()), 'features including', stats['building'], 'buildings', flush=True)


def render(key, layers):
    level, i, j = key
    scale = TILE / SPANS[level]
    origin = np.array((PAD - j*TILE, PAD + (i+1)*TILE), dtype=np.int32)
    factor = np.array((scale, -scale), dtype=np.float32)

    def pixels(points):
        # Round in world coordinates, then translate. Adjacent tiles use
        # identical vertex positions, including roads that cross their seam.
        return np.rint(points[:, ::-1] * factor).astype(np.int32) + origin

    a = np.full((TILE+2*PAD, TILE+2*PAD, 3), colour(FILL['land']), np.uint8)
    for kind, tint in FILL.items():
        for points in layers.get(kind, ()):
            cv2.fillPoly(a, [pixels(points)], colour(tint))
    lines = {k: [pixels(points) for points in layers.get(k, ())]
             for k, spec in LINE.items() if spec[level] and k in layers}
    for kind in CASED:
        if kind in lines:
            ct = 0xd3a05a if kind == 'highway' else 0xacb2b5
            cv2.polylines(a, lines[kind], False, colour(ct), LINE[kind][level] + 2)
    for kind, shapes in lines.items():
        cv2.polylines(a, shapes, False, colour(LINE[kind][2]), LINE[kind][level])
    image = cv2.resize(a[PAD:-PAD, PAD:-PAD], (SIZE, SIZE), interpolation=cv2.INTER_AREA)
    return zlib.compress(cv2.cvtColor(image, cv2.COLOR_BGR2BGRA).tobytes(), 6)


def audit(file, paths):
    keys, labels, sizes = set(), Counter(), Counter()
    with file.open('rb') as f:
        magic, count, *spans = struct.unpack('<4siii', f.read(16))
        assert magic == b'DMA1' and 0 < count <= 16384 and tuple(spans) == SPANS
        for _ in range(count):
            level, i, j, n, t = struct.unpack('<iiiii', f.read(20))
            key = level, i, j
            assert level in (0, 1) and key not in keys and 0 < n <= SIZE*SIZE*4+4096 and 0 <= t <= 524288
            keys.add(key)
            data = zlib.decompress(f.read(n))
            assert len(data) == SIZE*SIZE*4 and data[3::4] == b'\xff' * (SIZE*SIZE)
            sizes[level] += n+t+20
            for line in f.read(t).decode('utf8').splitlines():
                category, x, y, name = line.split('\t')
                assert int(category) in range(4) and name and len(name) <= 40
                assert abs(float(x)) < 50000 and abs(float(y)) < 50000
                labels[level] += 1
        assert not f.read()
    missing = blocks(paths, 0) - keys
    assert not missing, f'Missing map quadrants {sorted(missing)[:4]}'
    for level, span in enumerate(spans):
        assert math.hypot(142,107) * (600,5000)[level] / 284 < .495 * span
        assert labels[level]
    print('Verified', len(keys), 'tiles covering', sum(map(len, paths.values())), 'positions at both zooms')
    print('Near / wide:', [sizes[k] for k in range(2)], 'bytes,', [labels[k] for k in range(2)], 'labels')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('osm', type=Path)
    ap.add_argument('--gpx', type=Path)
    ap.add_argument('--roads', type=Path, default=ROADS)
    ap.add_argument('--output', type=Path, default=ATLAS/'Maps'/'belgia.dmap')
    ap.add_argument('--check', action='store_true')
    opts = ap.parse_args()
    paths = routes(opts.roads, opts.gpx)
    if opts.check:
        audit(opts.output, paths)
        return
    cv2.setNumThreads(1)
    keys = blocks(paths, 75 if opts.gpx else 18)
    tiles = {key: defaultdict(list) for key in keys}
    print('Building', len(tiles), 'DMA1 tiles', flush=True)
    read_osm(opts.osm, tiles)
    opts.output.parent.mkdir(parents=True, exist_ok=True)
    tmp = opts.output.with_suffix('.dmap.build')
    with tmp.open('wb') as f:
        f.write(struct.pack('<4siii', b'DMA1', len(tiles), *SPANS))
        for n, key in enumerate(sorted(keys)):
            layers = tiles.pop(key)
            data = render(key, layers)
            labels = sorted(set(layers['labels']))[:2500]
            text = ''.join(f'{k}\t{x}\t{y}\t{name}\n' for k,x,y,name in labels).encode('utf8')
            f.write(struct.pack('<iiiii', *key, len(data), len(text)))
            f.write(data)
            f.write(text)
            if n and n % 200 == 0:
                print(n, 'tiles,', f.tell(), 'bytes', flush=True)
    audit(tmp, paths)
    tmp.replace(opts.output)
    print(opts.output.name, opts.output.stat().st_size, 'bytes')


if __name__ == '__main__':
    main()
