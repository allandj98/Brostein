"""Build the real town silhouettes, shop fronts and local roads of Marina Alta.

Run after terrain.py. The input is osm.jsonl (OpenStreetMap contributors,
ODbL), the terrain.npz surface and the three evenly sampled course CSVs.
Units are metres north, east and above sea level. DPL2 holds permanent
footprints and per-160-metre packets of road surfaces and facade detail.
"""
from __future__ import annotations
import argparse
import json
import math
import re
import struct
import unicodedata
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np
from terrain import Ground, ROADS, read_roads, xy

HERE = Path(__file__).resolve().parent
WIDTH = {
    'trunk': 7.5, 'primary': 7., 'secondary': 6.7, 'tertiary': 6.,
    'unclassified': 5.4, 'living_street': 4.2, 'residential': 5.3,
    'service': 3.5, 'track': 3., 'pedestrian': 3.6, 'cycleway': 2.3
}
TILE = 160
PAVED = 3.68
PACK = struct.pack
PLASTER = (0xF4F1E5, 0xF9F8ED, 0xEDEADA, 0xFFF8ED, 0xEDE7D8,
           0xE5D4B6, 0xF9E9CE, 0xEFF3F0, 0xEEE0C2, 0xF6F2E4)
TILE_ROOF = (0xAE5F3E, 0xC37853, 0xB46442, 0xB56847, 0xC58461)
FLAT_ROOF = (0xD3B58F, 0xDCC9AC, 0xBA8A67, 0xE9D6BF, 0xC7B9AD)
COLORS = {'white': 0xF4F2E9, 'red': 0xAC503D, 'brown': 0x8A523D,
          'yellow': 0xEDC175, 'beige': 0xE2D4BE, 'grey': 0xA6A6A6,
          'gray': 0xA6A6A6, 'orange': 0xD68855, 'pink': 0xEFB1A6,
          'cream': 0xF2E4BF, 'blue': 0x91B6C3}


def color(value, default):
    value = value.lower()
    if re.fullmatch(r'#[0-9a-f]{6}', value):
        return int(value[1:], 16)
    return COLORS.get(value, default)


def number(s, default):
    found = re.match(r'\s*(\d+(?:[.,]\d+)?)', s)
    return float(found[1].replace(',', '.')) if found else default


def typeface():
    # The same signwriter as Oslo. Export only the strokes needed by
    # the actual tagged storefronts. Spanish accents retain their stems.
    src = (HERE.parents[1] / 'Source/DrivOslo/OsloStores.inl').read_text(encoding='utf8')
    chars = dict(re.findall(r"""case '([A-Z0-9+&.-])':[^\n]*?return "([/\d]+)";""", src))
    if len(chars) < 36:
        raise ValueError('Missing OsloStoreArt typeface')
    return chars


def sign_strokes(text, chars):
    if not text:
        return b''
    buf = bytearray()
    x = 0
    for ch in text.upper()[:24]:
        letter = unicodedata.normalize('NFD', ch)[0]
        if letter not in chars:
            x += 5
            continue
        for line in chars[letter].split('/'):
            v = list(map(int, line))
            for i in range(0, len(v) - 2, 2):
                buf.extend([x + v[i], v[i+1], x + v[i+2], v[i+3]])
        if ch in 'ÁÉÍÓÚ':
            buf.extend([x+2, 11, x+4, 13])
        if ch == 'Ñ':
            buf.extend([x, 11, x+2, 12, x+2, 12, x+4, 11, x+4, 11, x+6, 12])
        x += 9
    return bytes(buf[:1020])


class Lane:
    """Spatial bins over actual road segments, with vectorized projections."""
    def __init__(self, route, spacing=2):
        self.path = route
        self.xy = route[:, :2]
        self.steps = np.diff(self.xy, axis=0)
        self.unit = self.steps / np.hypot(*self.steps.T)[:, None]
        self.grid = defaultdict(list)
        self.spacing = spacing
        for i, (a, b) in enumerate(np.floor(self.xy[:-1:spacing] / 48.).astype(int)):
            self.grid[int(a), int(b)].append(i * spacing)
        self.cache = {}

    def candidates(self, a, b, depth):
        if (k := (a, b, depth)) in self.cache:
            return self.cache[k]
        found = []
        for x in range(a-depth, a+depth+1):
            for y in range(b-depth, b+depth+1):
                found.extend(self.grid.get((x, y), ()))
        self.cache[k] = ids = np.asarray(found, dtype=np.int32)
        return ids

    def near(self, points, radius, exact=True):
        """Return index, fraction, unsigned distance and signed transverse offset."""
        n = len(points)
        at, t = np.zeros(n, 'i'), np.zeros(n)
        d, side = np.full(n, 1e6), np.zeros(n)
        if n == 0:
            return at, t, d, side
        bins = np.floor(points / 48.).astype('i')
        keys = bins[:, 0] * 10000 + bins[:, 1]
        order = keys.argsort()
        starts = np.r_[0, np.flatnonzero(np.diff(keys[order])) + 1, n]
        r = math.ceil((radius + 2.5*self.spacing) / 48.)
        for first, last in zip(starts[:-1], starts[1:]):
            a, b = bins[order[first]]
            ids = self.candidates(int(a), int(b), r)
            if not len(ids):
                continue
            take = max(64, 250000 // len(ids))
            for s in range(first, last, take):
                idx = order[s:min(s+take, last)]
                x = points[idx, 0, None] - self.xy[ids, 0]
                y = points[idx, 1, None] - self.xy[ids, 1]
                if exact:
                    dx, dy = self.steps[ids].T
                    f = np.clip((x*dx+y*dy)/(dx*dx+dy*dy), 0., 1.)
                    x -= f*dx
                    y -= f*dy
                dist = x*x + y*y
                j = np.argmin(dist, axis=1)
                k = np.arange(len(idx)), j
                at[idx] = ids[j]
                d[idx] = np.sqrt(dist[k])
                if exact:
                    t[idx] = f[k]
                    u = self.unit[ids[j]]
                    side[idx] = y[k]*u[:, 0] - x[k]*u[:, 1]
        return at, t, d, side

    def z(self, at, fraction):
        return self.path[at, 2]*(1.-fraction) + self.path[at+1, 2]*fraction


def signed(a, b, p):
    return (b[0]-a[0])*(p[1]-a[1]) - (b[1]-a[1])*(p[0]-a[0])


def contour(points, tolerance):
    """Reduce minor facade jogs. Keep corners and concavities of the outer ring."""
    p = list(dict.fromkeys(map(tuple, points)))
    n = len(p)
    if n < 3 or n > 1300:
        return None
    while len(p) > 3:
        removed = False
        for i in reversed(range(len(p))):
            a, b, c = p[i-2], p[i-1], p[i]
            if abs(signed(a, c, b)) < tolerance * math.dist(a, c) or math.dist(a, b) < .24:
                del p[i-1]
                removed = True
                if len(p) == 3:
                    break
        if not removed:
            if len(p) <= 56:
                break
            tolerance *= 1.4
    area = sum(signed(p[0], p[i-1], p[i]) for i in range(2, len(p))) * .5
    if abs(area) < 6 or abs(area) > 48000:
        return None
    if area < 0:
        p.reverse()
    # Ear clipping rather than fanning from a vertex outside an L-shaped roof.
    v, faces = list(range(len(p))), bytearray()
    while len(v) > 2:
        for i in range(len(v)):
            a, b, c = v[i-2], v[i-1], v[i]
            if signed(p[a], p[b], p[c]) <= 0:
                continue
            if any(signed(p[a], p[b], p[k]) >= 0 and signed(p[b], p[c], p[k]) >= 0 and
                   signed(p[c], p[a], p[k]) >= 0 for k in v if k not in (a, b, c)):
                continue
            faces.extend((a, b, c))
            del v[i-1]
            break
        else:
            return None
    return np.array(p), bytes(faces), abs(area)


def shop(tags):
    if tags.get('campus'):return tags['campus']
    amenity = tags.get('amenity')
    kind = tags.get('shop') or tags.get('tourism')
    if not ('shop' in tags or amenity in ('bar','pharmacy','bank','restaurant','cafe','fuel','fast_food')
            or kind in ('hotel','hostel')):
        return ''
    return tags.get('name', '') or tags.get('brand', '') or {
        'pharmacy':'Farmacia','bar':'Bar','cafe':'Café','restaurant':'Restaurante',
        'hotel':'Hotel','bakery':'Panadería','supermarket':'Supermercado'
    }.get(amenity or kind, '')


def road_width(tag):
    highway = tag.get('highway', '').removesuffix('_link')
    if (highway not in WIDTH or tag.get('bridge','no') != 'no' or tag.get('tunnel','no') != 'no'
            or tag.get('area') == 'yes' or tag.get('indoor') == 'yes'):
        return 0.
    default = WIDTH[highway]
    if tag.get('oneway') in ('yes', '1') and tag.get('junction') != 'roundabout':
        default = max(2.9, default*.74)
    return min(10., max(2., number(tag.get('width',''), default)))


def extract(data):
    buildings, roads, signs, businesses, numbered = [], [], [], [], []
    for code, tags, lonlat, _ in map(json.loads, data):
        if not lonlat or tags.get('inner') == 'yes':
            continue
        if len(lonlat) == 1:
            if (label := shop(tags)):
                businesses.append((xy(lonlat[0]), label))
            poi = {'traffic_signals':1, 'bus_stop':2, 'crossing':3, 'street_lamp':4}.get(tags.get('highway'))
            if tags.get('public_transport') == 'platform' and tags.get('bus') == 'yes':
                poi = 2
            if tags.get('man_made') == 'lighthouse':
                poi = 5
            if poi:
                signs.append((xy(lonlat[0]), poi, tags))
        elif tags.get('building') not in (None,'no','roof','construction','ruins','carport','tent') and len(lonlat) > 3:
            pts = xy(lonlat)
            if np.linalg.norm(pts[0]-pts[-1]) < 1.:
                buildings.append((int(code[1:].split('.')[0]), tags, pts[:-1]))
        elif w := road_width(tags):
            c = 0xB69670 if tags.get('highway') == 'track' or tags.get('surface') in ('unpaved','dirt','sand') else (
                0xAA9D89 if tags.get('highway') == 'pedestrian' else 0x575A5B)
            line = xy(lonlat)
            roads.append((line, w, c))
            if tags.get('highway') in ('trunk','primary','secondary','tertiary','unclassified'):
                ref = tags.get('ref','').split(';')[0].strip().upper()
                if re.fullmatch(r'(N|CV|A)-[0-9]{3,4}[A-Z]?',ref):
                    numbered.append((line,ref))
    return buildings, roads, signs, businesses, numbered


def architectural_style(tags, key, area, ground):
    kind = tags['building']
    if tags.get('campus') or kind in ('school','kindergarten'):
        floors = int(max(1,min(12,number(tags.get('building:levels',''), 2))))
        return 0,floors,min(60.,max(3.,number(tags.get('height',''),3.6*floors+.6))),0xF4D7A5,0xB35A42
    industrial = kind in ('industrial','warehouse','hangar','retail','shed','garage','barn','supermarket','garages')
    church = kind in ('church','chapel','cathedral') or tags.get('amenity') == 'place_of_worship'
    if kind == 'greenhouse':
        return 2, 1, 3., 0xCFD3BD, 0xD7DDCF
    if church:
        return 3, 1, min(68., max(4., number(tags.get('height',''), 10.))), 0xF3E7CB, 0xB4744C
    typed = kind in ('hotel','apartments','office','dormitory') or tags.get('tourism') == 'hotel'
    if industrial:
        floors = 1
    elif area > 290 and (typed or ground < 60 and kind in ('yes','residential')):
        floors = (4 + key%4) if ground < 95 else 3 + key%2
    elif typed:
        floors = 3 + key%2
    else:
        floors = 1 if area < 42 else (2 if key%4 else (3 if ground < 450 else 1))
    measured = number(tags.get('height',tags.get('building:height','')),0.)
    if measured and not industrial:
        floors = round(measured/3.06)
    floors = max(1, min(18, int(number(tags.get('building:levels',''), floors))))
    h = measured or (5.8 if industrial and area > 130 else 3.00*floors + .56)
    roof = TILE_ROOF if tags.get('roof:shape') in ('gabled','hipped') or (
        tags.get('roof:shape') != 'flat' and not industrial and key%4 == 0 and floors < 4) else FLAT_ROOF
    wall = PLASTER[(key//13) % (5 if ground > 160 else len(PLASTER))]
    return (1 if industrial else 0, floors, max(2.8,min(68.,h)),
            color(tags.get('building:colour', ''), wall),
            color(tags.get('roof:colour', ''), 0xA4AEAF if industrial else roof[key%len(roof)]))


class Packets:
    def __init__(self, name, lane):
        self.name, self.lane = name, lane
        self.n = math.ceil((len(lane.path)-1)*2/TILE)
        self.r = [bytearray() for i in range(self.n)]
        self.f = [bytearray() for i in range(self.n)]
        self.p = [bytearray() for i in range(self.n)]
        self.open = []
        self.statistics = Counter()
        self.revisits = self.repeat_sections()

    def repeat_sections(self):
        """Share streamed scenery where a course returns along the same coast road.

        Each face, POI or side-road triangle has a single geographic owner.
        At a distant return or hairpin it will be outside the six-slot window.
        Reference it there, too, never twice within one visible window.
        """
        result = []
        path = self.lane.xy[:-1]
        for k in range(self.n):
            pts = path[k*80:(k+1)*80:7]
            nearby = set()
            for x,y in np.floor(pts/48.).astype(int):
                nearby.update(self.lane.candidates(int(x),int(y),2))
            candidates = np.array(sorted(nearby),dtype=int)
            delta = np.abs(candidates//80-k)
            keep = np.minimum(delta,self.n-delta) >= 6
            candidates = candidates[keep]
            matches = [k]
            if len(candidates):
                d = path[candidates,None,:]-pts
                d2 = np.min(d[:,:,0]**2 + d[:,:,1]**2,axis=1)
                for index in d2.argsort():
                    if d2[index] > 74**2:
                        break
                    t = candidates[index]//80
                    if all(min(abs(j-t),self.n-abs(j-t))>=6 for j in matches):
                        matches.append(int(t))
            result.append(matches)
        return result

    def save(self, folder, shells, count):
        data = bytearray(PACK('<4sIII', b'DPL2', self.n, count, len(shells)))
        data.extend(bytes(4*(self.n+1)))
        data.extend(shells)
        source = [[] for _ in range(self.n)]
        for i,tiles in enumerate(self.revisits):
            for t in tiles:
                source[t].append(i)
                self.statistics['shared_tiles'] += int(t!=i)
        for i in range(self.n):
            struct.pack_into('<I', data, 16+4*i, len(data))
            for batches in (self.r, self.f, self.p):
                batch = b''.join(batches[j] for j in source[i])
                data.extend(PACK('<I', len(batch)))
                data.extend(batch)
        struct.pack_into('<I', data, 16+4*self.n, len(data))
        (folder / (self.name+'-places.bin')).write_bytes(data)
        print(self.name, len(data), 'bytes', count, 'footprints', dict(self.statistics), flush=True)

    def openings(self, folder):
        # Mirror a curb opening only when the road branches really coincide.
        for a,b,side in self.open.copy():
            m = min(len(self.lane.unit)-1, int(round((a+b)*.25)))
            for t in self.revisits[m//80][1:]:
                idx = np.arange(t*80-75,t*80+155) % len(self.lane.unit)
                diff = self.lane.xy[idx] - self.lane.xy[m]
                dist = np.sum(diff*diff, axis=1)
                j = dist.argmin()
                turn = np.dot(self.lane.unit[m],self.lane.unit[idx[j]])
                if dist[j] < 4. and abs(turn) > .92:
                    station = 2.*idx[j]
                    self.open.append((station-(b-a)*.5, station+(b-a)*.5, side if turn>0 else -side))
        result = []
        for side in (-1, 1):
            matched = []
            for start, end, _ in sorted(v for v in self.open if v[2] == side):
                if matched and matched[-1][1]+.85 > start:
                    matched[-1][1] = max(matched[-1][1], end)
                else:
                    matched.append([max(0., start), min(end,(len(self.lane.path)-1)*2.)])
            result.extend((a, b, side) for a,b in matched if b>a)
        with (folder/(self.name+'-junctions.csv')).open('w') as f:
            for a, b, side in sorted(result):
                f.write(f'{a:.2f},{b:.2f},{side}\n')
        self.statistics['junctions'] = len(result)


def outline_samples(points):
    for j in range(len(points)):
        a, b = points[j-1], points[j]
        count = max(1, math.ceil(math.dist(a,b)/2.8))
        for k in range(count):
            yield a+(b-a)*k/count


def set_back(p, samples, projections, packets):
    """Trim the few corners inside the game road's fixed 7.36 m width.

    A street can be considerably narrower in the old towns. Intersect
    the original cadastral outline with its road-side buildable half
    planes and retain the actual back and side walls.
    """
    for (idx,t,d,_), lane in zip(projections,packets):
        for j in np.flatnonzero(d < 4.87):
            if d[j] < .1:
                return None
            origin = lane.lane.xy[idx[j]] + lane.lane.steps[idx[j]]*t[j]
            normal = (samples[j]-origin)/d[j]
            distance = (p-origin) @ normal - 5.03
            if distance.min() >= -.001:
                continue
            if distance.max() < 2.:
                return None
            out = []
            for k in range(len(p)):
                a,b = distance[k-1],distance[k]
                if (a>0) != (b>0):
                    out.append(p[k-1]+(p[k]-p[k-1])*(a/(a-b)))
                if b>0:
                    out.append(p[k])
            if len(out)<3:
                return None
            p = np.array(out)
    result = contour(p.tolist(), .10)
    if result is None:
        return None
    points = np.array(list(outline_samples(result[0])))
    return result if all(r.lane.near(points,8.)[2].min()>4.84 for r in packets) else None


def make_buildings(items, shops, packets, ground):
    if not items:
        return b'', 0
    alpha = typeface()
    centers = np.array([(pts.min(axis=0)+pts.max(axis=0))*.5 for _, _, pts in items])
    far = np.minimum.reduce([Lane(p.lane.path, spacing=10).near(centers, 375, False)[2] for p in packets])
    found, footprints, samples = [], [], []
    # Geographic order lets Unreal reject whole blocks outside the camera
    # frustum. The distant village generator starts at a radius of 354 m.
    sectors = np.floor(centers / 1536.).astype(int)
    order = np.argsort(sectors[:,0]*256+sectors[:,1],kind='stable')
    for i in order[far[order] <= 354.]:
        ident, tags, ring = items[i]
        near = far[i] < 100 or float(np.ptp(ring, axis=0).max()) > 100
        result = contour(ring.tolist(), .25 if near else .98)
        if not result:
            continue
        p, triangles, area = result
        begin = len(footprints)
        footprints.extend(p)
        if near:
            start = len(samples)
            # No wall may cut across the rider, including on a different return leg.
            samples.extend(outline_samples(p))
            end = len(samples)
        else:
            start = end = 0
        found.append((ident, tags, p, triangles, area, start, end, begin, sectors[i]))
    if not found:
        return b'', 0
    corners = np.array(footprints)
    alt = ground.height(*corners.T)
    samples = np.asarray(samples).reshape(-1,2)
    projected = [r.lane.near(samples,9.) for r in packets]
    dist = np.minimum.reduce([proj[2] for proj in projected])
    names = defaultdict(list)
    for q, caption in shops:
        names[tuple(np.floor(q / 12.).astype(int))].append((q,caption))
    # Only display a name on a building if its node is actually inside.
    def occupant(p):
        a, b = np.floor(np.array([p.min(axis=0),p.max(axis=0)]) / 12.).astype(int)
        for u in range(a[0], b[0]+1):
            for v in range(a[1], b[1]+1):
                for xy0, name in names.get((u,v), ()):
                    x, y = xy0
                    inside = False
                    for k, (x1, y1) in enumerate(p):
                        x0, y0 = p[k-1]
                        if (y0>y) != (y1>y) and x < (x1-x0)*(y-y0)/(y1-y0)+x0:
                            inside = not inside
                    if inside:
                        return name
        return ''
    count, blob = 0, bytearray()
    faces, mids = [], []
    for ident, tags, p, triangles, area, start, end, begin, sector in found:
        near = end>start
        clearance = float(dist[start:end].min()) if near else 250.
        elevations = alt[begin:begin+len(p)]
        if clearance < 4.87:
            region = [tuple(values[start:end] for values in projection) for projection in projected]
            trimmed = set_back(p,samples[start:end],region,packets)
            if not trimmed or trimmed[2]<area*.40:
                continue
            p, triangles, area = trimmed
            elevations = ground.height(*p.T)
            clearance = 4.84
        base = float(np.mean(elevations))
        key = (ident * 2654435761) & 0xffffffff
        style, floors, height, wall, roof = architectural_style(tags, key, area, base)
        low = float(elevations.min())-max(2.,float(np.ptp(elevations))*.4)
        top = min(1450., max(base+height, float(elevations.max())+1.7))
        if not -200. < low < base < top < 1500.:
            continue
        offset = len(blob)
        pitched = len(p)==4 and (tags.get('roof:shape') in ('gabled','hipped') or
                                 (roof in TILE_ROOF and area<650 and floors<=3))
        district = (int(sector[0])+32)*64 + int(sector[1])+32
        bits = style | (floors<<8) | (int(pitched)<<16) | (district<<17)
        blob.extend(PACK('<IIIIfff', len(p), bits, wall, roof, low, base, top))
        blob.extend(p.astype('<f').tobytes())
        blob.extend(triangles)
        count += 1
        if tags.get('campus'):print('Campus',ident,tags['campus'],round(clearance),flush=True)
        if clearance > 70. or style == 2:
            continue
        name = (shop(tags) or occupant(p)) if clearance < 32. or tags.get("campus") else ''
        for j in range(len(p)):
            a,b = p[j-1],p[j]
            length = math.dist(a,b)
            if length < 1.4:
                continue
            normal = np.array([b[1]-a[1],a[0]-b[0]])/length
            mids.append(.5*(a+b))
            faces.append((offset, j, normal, length, name, key, clearance))
    if not faces:
        return blob, count
    mid = np.asarray(mids)
    facez = ground.height(*mid.T)
    for r in packets:
        i,t,d,side = r.lane.near(mid, 66.)
        normal = np.array([v[2] for v in faces])
        towards = r.lane.xy[i]+r.lane.steps[i]*t[:,None]-mid
        score = np.sum(normal*towards, axis=1)/np.maximum(.01, d)
        front = (d < 65.) & (score > -.18)
        captioned = set()
        # The entrance and the sign belong on the best street-facing wall.
        for j in np.argsort(d-score*16.):
            if not front[j]:
                continue
            offset, wall, _, length, name, key, clear = faces[j]
            label = b''
            entrance = length > 3.45 and offset not in captioned and score[j] > .25
            if entrance:
                captioned.add(offset)
                if name and d[j] < 60.:
                    label = sign_strokes(name, alpha)
            detail = PACK('<IBBBBIff',offset,wall,len(label)//4, int(entrance), int(clear>5.94),
                          key, d[j],facez[j])
            station = int(i[j])//(TILE//2)
            r.f[station].extend(detail+label)
            r.statistics['facades'] += 1
            r.statistics['shopfronts'] += int(bool(label))
    return blob, count


def corner_samples(roads, packets):
    if not roads:
        return np.empty((0,4,2)), np.empty(0), np.empty(0)
    # Resample only OSM spans which can be seen from one of the ridden routes.
    xy0, widths, paint = [], [], []
    for p,w,c in roads:
        if len(p)<2:
            continue
        q = np.vstack((p[:1], p, p[-1:]))
        xy0.append(np.stack((q[:-3],q[1:-2],q[2:-1],q[3:]),axis=1))
        widths.extend([w]*(len(p)-1))
        paint.extend([c]*(len(p)-1))
    segs = np.concatenate(xy0)
    width = np.asarray(widths)
    colors = np.asarray(paint)
    length = np.hypot(*(segs[:,2]-segs[:,1]).T)
    mid = (segs[:,1]+segs[:,2])*.5
    dist = np.minimum.reduce([Lane(p.lane.path, spacing=7).near(mid,185,False)[2] for p in packets])
    mask = (dist < 95.+length/2.) & (length>.10) & (length < 1700.)
    segs,width,colors,length = segs[mask],width[mask],colors[mask],length[mask]
    # Miter directions at OSM vertices keep the shoulder continuous on bends.
    along = (segs[:,2]-segs[:,1])/length[:,None]
    def lateral(v):
        v /= np.maximum(.001, np.hypot(*v.T))[:,None]
        tangent = along+v
        tangent /= np.maximum(.001, np.hypot(*tangent.T))[:,None]
        scale = width*.5 / np.maximum(.76, np.sum(tangent*along,axis=1))
        return np.column_stack((-tangent[:,1], tangent[:,0]))*scale[:,None]
    l0 = lateral(segs[:,1]-segs[:,0])
    l1 = lateral(segs[:,3]-segs[:,2])
    n = np.ceil(length/2.15).astype(int)
    k = np.repeat(np.arange(len(n)),n)
    begin = (np.arange(len(k)) - np.repeat(np.cumsum(n)-n,n))/n[k]
    end = begin+1./n[k]
    def row(f):
        center = segs[k,1]+(segs[k,2]-segs[k,1])*f[:,None]
        side = l0[k]+(l1[k]-l0[k])*f[:,None]
        return center-side,center+side
    a,b = row(begin)
    d,c = row(end)
    return np.stack((a,b,c,d),axis=1),width[k],colors[k]


def side_roads(quad, width, paint, pack, ground):
    if len(quad)==0:
        return
    lane = pack.lane
    mid = quad.mean(axis=1)
    i, f, dist, offset = lane.near(mid,90.)
    mask = (dist > 2.85) & (dist < 77.)
    quad, width, paint = quad[mask],width[mask],paint[mask]
    i,f,dist,offset = i[mask],f[mask],dist[mask],offset[mask]
    arm = quad[:,3]+quad[:,2]-quad[:,1]-quad[:,0]
    arm /= np.maximum(.0001,np.hypot(*arm.T))[:,None]
    crossing = np.abs(arm[:,1]*lane.unit[i,0]-arm[:,0]*lane.unit[i,1])
    # Leave the travelled carriageway to its own road mesh and lane paint.
    good = ~((dist < 4.4) & (crossing < .24))
    qp = quad.reshape(-1,2)
    ids, t, d, lateral = lane.near(qp,110.)
    edge = np.repeat(np.sign(offset),4)
    bounded = (lateral*edge < 4.05) & (np.abs(lateral)<8.) & (np.repeat(dist,4)<10.)
    right = np.column_stack((-lane.unit[ids,1],lane.unit[ids,0]))
    qp[bounded] += right[bounded]*(3.64*edge[bounded]-lateral[bounded])[:,None]
    d[bounded] = 3.64
    xyz = np.column_stack((qp, ground.height(*qp.T)))
    # Stitch to the road crown at its exact relative level, then drape over
    # the same triangle surface as the main landscape.
    road_z = lane.z(ids,t)-.058
    mix = np.clip((d-3.7)/1.7,0.,1.)
    xyz[:,2] = road_z*(1-mix) + (xyz[:,2]+.064)*mix
    xyz = xyz.reshape((-1,4,3))
    # A coarse surface model sometimes connects a road cutting to a distant
    # rooftop. Do not paint a vertical stripe up the cut face. Fade the end
    # into a gravel apron, with a tiny crossfall on the visible continuation.
    da = (xyz[:,3]+xyz[:,2]-xyz[:,1]-xyz[:,0])*.5
    db = (xyz[:,1]+xyz[:,2]-xyz[:,0]-xyz[:,3])*.5
    steepness = np.maximum(abs(da[:,2])/np.maximum(.40,np.hypot(*da[:,:2].T))/.32,
                           abs(db[:,2])/np.maximum(.65,np.hypot(*db[:,:2].T))/.24)
    fade = np.clip((steepness-.48)/.52,0.,1.)*np.clip((dist-5.)/5.,0.,1.)
    fade = np.maximum(fade, np.clip((dist-42.)/30.,0.,1.))
    # Extra samples across wide side streets prevent the old two long
    # triangles from poking through the terrain at entrances and bends.
    pairs = xyz[:,[[0,1],[3,2]],:]
    half = pairs.mean(axis=2)
    h = ground.height(half[:,:,0],half[:,:,1])+.064
    bound = d.reshape(-1,4).min(axis=1)
    half[:,:,2] += np.clip(h-half[:,:,2],-.16,.22)*np.clip((bound-3.7)/1.6,0.,1.)[:,None]
    for j in np.flatnonzero(good):
        station = (float(i[j])+f[j])*2.
        if dist[j] < 5.4:
            h = min(8., .45 + .50*width[j]/max(.46,crossing[j]))
            pack.open.append((station-h, station+h, 1 if offset[j] > 0 else -1))
        b = pack.r[int(i[j])//(TILE//2)]
        if fade[j]>=1.:
            continue
        color0 = int(paint[j])
        if fade[j] > .01:
            color0 = sum(round(((color0>>s)&255)*(1.-fade[j])+((0xB5A17D>>s)&255)*fade[j])<<s for s in (0,8,16))
        a0,a1,a2,a3 = xyz[j]
        m,n = half[j]
        tris = ((a0,m,n),(a0,n,a3),(m,a1,a2),(m,a2,n))
        if width[j]<3. or dist[j]>42.:
            tris = ((a0,a1,a2),(a0,a2,a3))
        for a,c,e in tris:
            orientation = signed(a,c,e)
            if abs(orientation)>.005:
                b.extend(PACK('<I9f',color0,*a,*c,*e))
                pack.statistics['road_triangles'] += 1


def control_points(pois, pack, ground):
    if not pois:
        return
    lane = pack.lane
    coords = np.array([p[0] for p in pois])
    ids, t, dist, off = lane.near(coords, 170.)
    taken = defaultdict(list)
    marks = []
    for n, (pt, kind, tags) in enumerate(pois):
        at = ids[n]
        if dist[n] > {1:5.,2:11.,3:2.7,4:9.,5:165.}[kind]:
            continue
        s = (at+t[n])*2.
        if any(abs(prev-s) < (18. if kind == 1 else 4.) for prev in taken[kind]):
            continue
        taken[kind].append(s)
        along = lane.unit[at]
        right = np.array([-along[1],along[0]])
        side = -1 if off[n] < 0 and kind in (2,4) else 1
        pos = lane.xy[at]+lane.steps[at]*t[n]
        if kind == 3:
            if tags.get('crossing:markings') == 'no' or tags.get('crossing') in ('unmarked','no'):
                continue
            # Sample both ends at the lane's actual height, including crown.
            z = lane.z(at,t[n])
            slope = .5*(lane.path[at+1,2]-lane.path[at,2])
            for k in range(-4,5):
                corners = []
                for x,y in ((-1.55,-.22),(-1.55,.22),(1.55,.22),(1.55,-.22)):
                    y += k*.72
                    corners.append((*tuple(pos+along*x+right*y),z+x*slope-.028*(y/3.35)**2+.016))
                for triangle in ((0,1,2),(0,2,3)):
                    pack.r[at//80].extend(PACK('<I9f',0xEDEBE0,*(v for m in triangle for v in corners[m])))
            pack.statistics['crossings'] += 1
            continue
        if kind != 5 and any(a-.6 <= s <= b+.6 and j == side for a,b,j in pack.open):
            continue
        anchor = pt if kind==5 else pos+right*side*max(4.92,dist[n])
        marks.append((at,kind,anchor,along*side))
    if not marks:
        return
    corners = np.array([r[2] for r in marks])
    heights = ground.height(*corners.T)
    clear = lane.near(corners,9.)[2]
    for (k,kind,x,v),z,d in zip(marks,heights,clear):
        if d < 4.76 or (kind == 5 and d < 9.):
            continue
        pack.p[k//80].extend(PACK('<I5f',kind,*x,z,*v))
        pack.statistics[{1:'signals',2:'bus_stops',4:'lamps',5:'lighthouse'}[kind]] += 1


def route_shields(numbered, pack, ground):
    """Project real route references onto sustained coincident road spans.

    These are supplementary in-game direction cues, not claimed survey
    positions of physical signposts. No invented kilometre or destination.
    """
    if not numbered:
        return
    points, directions, refs = [], [], []
    for line, ref in numbered:
        for a,b in zip(line,line[1:]):
            length = math.dist(a,b)
            if not .8 < length < 2300:
                continue
            n = math.ceil(length/14.)
            tangent = (b-a)/length
            for j in range(n):
                points.append(a+(b-a)*((j+.5)/n))
                directions.append(tangent)
                refs.append(ref)
    if not points:
        return
    lane = pack.lane
    at, t, d, _ = lane.near(np.array(points), 6.)
    parallel = np.abs(np.sum(lane.unit[at] * np.array(directions),axis=1))
    series = defaultdict(list)
    for j in np.flatnonzero((d < 2.65) & (parallel > .97)):
        series[refs[j]].append((at[j]+t[j])*2.)
    signs, taken = [], []
    for label, stations in sorted(series.items()):
        ordered = np.sort(stations)
        for run in np.split(ordered,np.flatnonzero(np.diff(ordered)>61.)+1):
            if len(run)<6 or run[-1]-run[0]<98.:
                continue
            next_at = run[0]+36.
            for s in run:
                if s < next_at or s>run[-1]-25. or any(abs(s-x)<480. for x in taken):
                    continue
                if any(a-8.<s<b+8. and side==1 for a,b,side in pack.open):
                    continue
                k = min(len(lane.unit)-1, int(s*.5))
                along = lane.unit[k]
                if abs(np.dot(lane.unit[max(0,k-5)],lane.unit[min(len(lane.unit)-1,k+5)]))<.976:
                    continue
                anchor = lane.xy[k]+np.array([-along[1],along[0]])*5.32
                taken.append(s)
                signs.append((k,label,anchor,along))
                next_at = s+2200.
    if not signs:
        return
    anchors = np.array([a for k,label,a,along in signs])
    heights = ground.height(*anchors.T)
    clear = lane.near(anchors, 8.)[2]
    alpha = typeface()
    for (k,label,a,along),height,limit in zip(signs,heights,clear):
        if limit < 5.1 or abs(lane.path[k,2]-height)>1.2:
            continue
        strokes = sign_strokes(label,alpha)
        code = 6 if label.startswith('N') else 7 if label.startswith('A') else 8
        pack.p[k//80].extend(PACK('<I5fI',code,*a,height,*along,len(strokes))+strokes)
        pack.statistics['road_shields'] += 1


def flyovers(workdir, packets, ground):
    """Autopista del Mediterráneo crossings mapped as elevated spans.

    Each deck is projected from its own mapped motorway alignment. The
    surveyed layer determines whether it exists above the rider. The DSM
    is coarser than this grade separation, so estimate a common safe level
    for both decks instead of projecting them onto the local road.
    """
    bridges = []
    with (workdir/'osm.jsonl').open(encoding='utf8') as fp:
        for _,tag,coords,_ in map(json.loads,fp):
            if (tag.get('highway')=='motorway' and tag.get('ref')=='AP-7' and
                tag.get('bridge')=='yes' and tag.get('layer')=='1' and not tag.get('tunnel')):
                bridges.append(xy(coords))
    for p in packets:
        data = []
        lane = p.lane
        for line in bridges:
            v = line[-1]-line[0]
            length = math.hypot(*v)
            if not 15.<length<90.:
                continue
            v /= length
            w = np.array([-v[1],v[0]])
            dist = np.arange(0.,length,.25)
            sample = line[0]+dist[:,None]*v
            at,t,d,_ = lane.near(sample,8.)
            j = int(d.argmin())
            if d[j]>1.5 or abs(np.dot(lane.unit[at[j]],v))>.70:
                continue
            o = sample[j]
            abutments = []
            for side, extent in ((-1,dist[j]),(1,length-dist[j])):
                # Keep a clear span over the local road and its shoulder.
                x = max(extent,13.)
                while x<35.:
                    probe = np.array([o+v*((x+dx)*side)+w*y
                                      for dx in (-1.25,0.,1.25) for y in range(-6,7)])
                    if lane.near(probe,16.)[2].min() > 6.5:
                        break
                    x+=.5
                if x>=35.:
                    raise ValueError('No safe AP-7 abutment')
                end = o+v*((x+60.)*side)
                abutments.append((x,float(ground.height(*end))))
            nearby = lane.path[max(0,at[j]-7):at[j]+8,2]
            data.append((at[j],o,v,float(nearby.max()),abutments))
        if not data:
            continue
        deck = round(max(row[3] for row in data)+8.3,1)
        for k,o,v,z,ends in data:
            p.p[k//80].extend(PACK('<I9f',9,*o,deck,*v,*ends[0],*ends[1]))
            p.statistics['overpasses'] += 1
            print(p.name,'AP-7 at',k*2,'m, min free height',round(deck-z-1.78,2),
                  'm, abutments',ends,flush=True)


def campus_signs(items,workdir,packets):
    # Match a school name to its main mapped building inside the boundary.
    centres=np.array([np.mean(p,axis=0) for _,_,p in items])
    logged=[]
    for line in (workdir/'osm.jsonl').open(encoding='utf8'):
        if '"school"' not in line and '"kindergarten"' not in line:continue
        rid,t,p,_=json.loads(line)
        if t.get('amenity') not in ('school','kindergarten') or len(p)<4 or not t.get('name'):continue
        poly=xy(p)
        low=poly.min(0);high=poly.max(0)
        inside=np.flatnonzero((centres[:,0]>=low[0]) & (centres[:,1]>=low[1]) & (centres[:,0]<=high[0]) & (centres[:,1]<=high[1]))
        candidates=[]
        for k in inside:
            x,y=centres[k]
            if sum(1 for (a,b),(u,v) in zip(poly,poly[1:]) if (v>y)!=(b>y) and x<a+(y-b)*(u-a)/(v-b))%2==0:continue
            ident,tags,ring=items[k]
            if tags.get('building') in ('shed','garage','roof','garages','service'):continue
            size=float(np.prod(np.ptp(ring,axis=0)))
            if size>36:candidates.append((size*(1+int(tags['building']=='school')),k))
        name=t['name'].replace("Col·legi d'Educació Infantil i Primària","CEIP").replace("Institut d'Educació Secundària","IES").replace('Colegio de Educación Infantil y Primaria','CEIP').replace('Escola Infantil','EI')
        if candidates:
            k=max(candidates)[1];items[k][1]['campus']=name
        for course in packets:
            at,f,d,side=course.lane.near(poly,220.)
            if d.min()<190:logged.append([course.name,rid,name,int(at[d.argmin()])*2,round(float(d.min())),len(candidates)])
    (workdir/'campus.json').write_text(json.dumps(logged,ensure_ascii=False,indent=1))

def build(workdir, road_dir, output, openings_only=False):
    class Flat:
        @staticmethod
        def height(x,y):
            return np.zeros_like(x)
    packets = [Packets(name,Lane(path)) for name,path in read_roads(road_dir).items()]
    with (workdir/'osm.jsonl').open(encoding='utf8') as fp:
        items, roads, pois, shops, numbered = extract(fp)
    print(len(items),'footprints',len(roads),'road ways',len(pois),'POIs in source',flush=True)
    if not openings_only:
        campus_signs(items,workdir,packets)
    ground = Flat() if openings_only else Ground(workdir)
    pieces = corner_samples(roads, packets)
    for p in packets:
        side_roads(*pieces,p,ground)
        p.openings(workdir)
        if not openings_only:
            control_points(pois,p,ground)
            route_shields(numbered,p,ground)
        print(p.name,dict(p.statistics),flush=True)
    if openings_only:
        return
    del pieces
    flyovers(workdir,packets,ground)
    shells,count = make_buildings(items,shops,packets,ground)
    for p in packets:
        p.save(output,shells,count)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('workdir',type=Path)
    parser.add_argument('--roads',type=Path,default=ROADS)
    parser.add_argument('--output',type=Path,help='Output directory, defaults to workdir')
    parser.add_argument('--openings-only',action='store_true',help='Precompute curb openings before terrain is available')
    args = parser.parse_args()
    build(args.workdir,args.roads,args.output or args.workdir,args.openings_only)
