"""Map the legacy, modelled HAM2 rides and the 250 m indoor track.

HAM2 has local coordinates rather than a geodetic origin. Do not register an
OSM map on top of it. The route layer is drawn separately by the atlas.
"""
from math import cos, sin, pi
import gzip
import struct

import numpy as np


_FACE = np.dtype([('colour', '<u4'), ('xyz', '<f4', (3, 3))])
_TREE = np.dtype([('model', '<u4'), ('pose', '<f4', 5)])


def _cells(file):
    # A clean source checkout stores the two large HAM2 meshes gzipped.
    packed = file.parents[2]/'Route'/'HamarSpania'/(file.name+'.gz')
    raw = file.read_bytes() if file.is_file() else gzip.decompress(packed.read_bytes())
    tag, count = struct.unpack_from('<4sI', raw)
    if tag != b'HAM2' or count not in (256, 622):
        raise ValueError(f'Not a legacy HAM2 scene: {file}')
    offset = 8
    for cell in range(count):
        n, k = struct.unpack_from('<II', raw, offset)
        offset += 8
        faces = np.frombuffer(raw, _FACE, n, offset)
        offset += n * _FACE.itemsize
        trees = np.frombuffer(raw, _TREE, k, offset)
        offset += k * _TREE.itemsize
        yield cell, faces['colour'] & 0xffffff, faces['xyz'], trees
    if offset != len(raw):
        raise ValueError(f'Unexpected trailing bytes in {file}')


def _hull(points):
    # Monotone chain on the model vertices, not the triangle bounding boxes.
    xy = sorted(set(map(tuple, points.tolist())))
    def half(items):
        out = []
        for x, y in items:
            while len(out) >= 2:
                a, b = out[-2]
                c, d = out[-1]
                if (c-a)*(y-b) > (d-b)*(x-a):
                    break
                out.pop()
            out.append((x, y))
        return out
    return half(xy)[:-1] + half(reversed(xy))[:-1]


def _box(x, y, w, h):
    return [(x-w, y-h), (x+w, y-h), (x+w, y+h), (x-w, y+h)]


def _arena(routes, emit):
    # The roof of the hall is offset from the lane used for the starting grid.
    arena = np.fromfile(routes/'hamar-arena.bin', _FACE)
    for tint, kind in [(0x407790, 'water'), (0x77894c, 'park'),
                       (0xa4a49f, 'sport'), (0x51585a, 'parking'),
                       (0x54595d, 'parking')]:
        corners = arena['xyz'][(arena['colour'] & 0xffffff) == tint, :, :2]
        emit(kind, _hull(corners.reshape(-1, 2)))
    roof = arena['xyz'][np.isin(arena['colour'] & 0xffffff,
                                 [0x52606b, 0x556370]), :, :2].reshape(-1, 2)
    emit('building', _hull(roof))
    emit('place', [(0, -56)], 'Vikingskipet')
    emit('poi', [(0, 83)], 'Parkering')
    emit('lake', [(0, -325)], 'Åkersvika')


def _footprints(xyz, seen, kind, emit):
    # Each base or flat parapet consists of two triangles. Recover its four
    # corners from a single triangle and remove duplicate top/bottom faces.
    flat = xyz[np.ptp(xyz[:, :, 2], axis=1) < .02, :, :2].astype(float)
    for v in flat:
        opposite = ((np.roll(v, -1, axis=0)-np.roll(v, 1, axis=0))**2).sum(axis=1)
        i = int(opposite.argmax())
        a, b, c = v[i-1], v[i], v[(i+1) % 3]
        centre = (a+c)/2
        key = (kind, *np.rint(centre*2).astype(int).tolist())
        if key not in seen:
            seen.add(key)
            emit(kind, [tuple(a), tuple(b), tuple(c), tuple(a+c-b)])


def _landmarks(route, stations, emit):
    for metres, name in stations:
        i = min(len(route)-2, metres // 2)
        x, y = route[i] + (route[i+1]-route[i]) * ((metres % 2)/2)
        emit('place', [(x, y)], name)


def build(routes, emit):
    """Recover the visible settlement and forest belts from the two game meshes."""
    seen = set()
    for name in ('hamar-gasbu', 'hamar-tangen'):
        route = np.loadtxt(routes/(name+'.csv'), delimiter=',', usecols=(0, 1))
        if name == 'hamar-tangen':
            _landmarks(route, [(10783, 'Stange'), (23043, 'Tangen'),
                               (39315, 'Romedal'), (48925, 'Ridabu')], emit)
        else:
            _landmarks(route, [(6520, 'Ingeberg'), (15093, 'Gåsbu')], emit)
        for cell, tint, mesh, trees in _cells(routes/(name+'.bin')):
            # Tangen joins the same climb and descent as the short course.
            if name == 'hamar-tangen' and (cell < 2 or cell >= 417):
                continue
            _footprints(mesh[(tint == 0x98948b) | (tint == 0x36404d)],
                        seen, 'building', emit)
            # Each tile spans 128 m. Use its original terrain cross-sections
            # to generalise land cover. Never draw the enormous far LOD fans.
            p = route[64*cell:min(len(route), 64*(cell+1)+1)]
            if len(p) < 2:
                continue
            along = p[-1]-p[0]
            side = np.array([-along[1], along[0]]) / max(1., np.linalg.norm(along))
            mid = p.mean(axis=0)
            if np.linalg.norm(mid) < 185.:
                continue
            homes = (tint == 0x98948b).sum() / 12
            woods = (trees['model'] < 6).sum()
            urban = homes >= 2 or (tint == 0x898886).sum() >= 12
            band = 0x6e8944 if urban and woods <= 4 else 0x788d4e
            verts = mesh[(tint == band) | (tint == 0x839653), :, :2].reshape(-1, 2)
            if len(verts):
                # Remove shared triangle vertices and simplify to 4 m for the atlas.
                verts = np.unique(np.rint(verts/4).astype(np.int32), axis=0)*4
                lateral = (verts-mid) @ side
                for sign in (-1, 1):
                    edge = verts[lateral*sign > 0]
                    if len(edge) < 3:
                        continue
                    outline = _hull(edge)
                    if len(outline) >= 3:
                        emit('forest' if woods > 4 else 'urban' if urban else 'field', outline)
            # Explicit tree clusters and sidewalks close to the riding line.
            growth = trees['pose'][trees['model'] < 11, :2]
            for sign in (-1, 1):
                cluster = growth[((growth-mid)@side)*sign > 0]
                if len(cluster) >= 4:
                    outline = _hull(cluster.round().astype(int))
                    if len(outline) >= 3:
                        emit('forest' if woods else 'park', outline)
                if (tint == 0x898886).sum() >= 36:
                    walk = mesh[tint == 0x898886, :, :2].reshape(-1, 2)
                    walk = walk[((walk-mid)@side)*sign > 0]
                    if len(walk):
                        order = ((walk-mid)@along).argsort()
                        emit('path', [tuple(a) for a in walk[order][:-1:30]] +
                             [tuple(walk[order[-1]])])
    _arena(routes, emit)
    # Ingeberg island and circulating carriageway, directly from HAM2 tint 49494d.
    def circle(r):
        return [(4995+r*cos(i*pi/16), 2200+r*sin(i*pi/16)) for i in range(33)]
    emit('street', circle(12))
    emit('park', circle(8)[:-1])


def build_track(routes, emit):
    """The same raised-cosine transition and dimensions as VelodromePath.h."""
    radius = 36./(pi/2)
    def angle(q):
        x = max(q-18.5, 0.)
        return (.5*(x-16*sin(pi*x/16)/pi) if x < 16. else x-8.)/radius
    # Integrate once and reflect the four quarters as in the simulator.
    samples = np.arange(501)*.125
    arc = np.array([angle(float(t)) for t in samples])
    half = np.array([angle(float(t)+.0625) for t in samples[:-1]])
    def integrate(f):
        return np.r_[0., np.cumsum((f(arc[:-1])+4*f(half)+f(arc[1:]))/48)]
    x, y = integrate(np.cos), -integrate(np.sin)
    y -= y[-1]
    def oval(distance):
        quarter = [(float(x[i]+distance*sin(arc[i])), float(y[i]+distance*cos(arc[i])))
                   for i in range(0, 501, 20)]
        side = quarter+[(x, -y) for x, y in reversed(quarter[:-1])]
        return side+[(-x, y) for x, y in reversed(side[1:-1])]
    # The caller supplies the racing line. Draw stands, wooden banking,
    # safety apron, team bays, finish stripe and the central warm-up space.
    # Industrial is the neutral grey layer below the track and apron colours.
    emit('industrial', oval(19.8))
    emit('sand', oval(7.2))
    emit('sport', oval(-1.12))
    for sign in (-1., 1.):
        emit('parking', _box(0., 12*sign, 34.15, 4.65))
        for j in range(-3, 4):
            emit('building', _box(j*9.2, 11.3*sign, 3.95, .85))
    emit('path', [(0., float(y[0])-1.12), (0., float(y[0])+7.2)])
    emit('poi', [(0., float(y[0])+13.)], 'Mål')
    emit('place', [(0., 0.)], 'Ghettodromen')
