"""Generate the Torrox terrain shared by all three Unreal rides.

Input directory: Copernicus GLO-30 geographic GeoTIFFs for N36W005 and
N36W004 (or equivalent geographic elevation tiles) and osm.jsonl. The OSM
extract stores [id, tags, [[lon,lat], ...], node_ids] on each line.
The three ride CSVs use x north, y east, z altitude, all in metres.
"""
from __future__ import annotations

import argparse
import gzip
import json
import math
import re
import struct
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
ROADS = HERE.parents[1] / 'Content' / 'DrivData'
COURSES = ('torrox-competa', 'torrox-frigiliana', 'torrox-gran-vuelta')
LAT, LON = 36.75, -3.95
NORTH, EAST = 110980., 89300.


def read_roads(directory=ROADS):
    return {k: np.loadtxt(Path(directory) / (k + '.csv'), delimiter=',') for k in COURSES}


def xy(lon_lat):
    pair = np.asarray(lon_lat)
    return (pair[..., ::-1] - (LAT, LON)) * (NORTH, EAST)


def _grid_height(grid, i, j):
    """Bilinear interpolation with a clamped edge."""
    x = np.clip(i, 0, grid.shape[1] - 1)
    y = np.clip(j, 0, grid.shape[0] - 1)
    l = np.minimum(x.astype('i'), grid.shape[1] - 2)
    t = np.minimum(y.astype('i'), grid.shape[0] - 2)
    dx = x - l
    dy = y - t
    a = grid[t, l] * (1. - dx) + grid[t, l+1] * dx
    b = grid[t+1, l] * (1. - dx) + grid[t+1, l+1] * dx
    return a * (1. - dy) + b * dy


class DEM:
    """WGS84 elevation surface in metres. Accepts Python scalars or arrays."""

    def __init__(self, directory):
        self.tiles = []
        for f in sorted(Path(directory).iterdir()):
            name = f.name.lower()
            if not f.is_file():
                continue
            if name.endswith(('.tif', '.tiff')):
                with Image.open(f) as im:
                    tags = im.tag_v2
                    if not (33550 in tags and 33922 in tags):
                        continue
                    dx, dy, _ = tags[33550]
                    if not (0 < dx < 0.01 and 0 < dy < 0.01):
                        continue
                    i, j, _, x, y, _ = tags[33922][:6]
                    x -= i * dx
                    y += j * dy
                    # GTRasterTypeGeoKey 1025: the Copernicus global grid is
                    # PixelIsPoint, unlike images referenced to pixel corners.
                    keys = tags.get(34735, ())
                    point = any(keys[k] == 1025 and keys[k+3] == 2 for k in range(4, len(keys)-3, 4))
                    if not point:
                        x += .5 * dx
                        y -= .5 * dy
                    grid = np.asarray(im, dtype='f')
                    if grid.ndim != 2:
                        continue
            elif name.endswith(('.hgt', '.hgt.gz', '.hgt.zip')):
                tile = re.search(r'n(\d\d)w(\d\d\d)', name)
                if tile is None:
                    continue
                if name.endswith('.gz'):
                    data = gzip.decompress(f.read_bytes())
                elif name.endswith('.zip'):
                    with zipfile.ZipFile(f) as zf:
                        data = zf.read(next(p for p in zf.namelist() if p.lower().endswith('.hgt')))
                else:
                    data = f.read_bytes()
                w = math.isqrt(len(data) // 2)
                grid = np.frombuffer(data, '>i2').reshape(w, w).astype('f')
                dx = dy = 1. / (w - 1)
                x = -float(tile.group(2))
                y = 1. + float(tile.group(1))
            else:
                continue
            if not np.all(np.isfinite(grid)) or grid.min() < -500. or grid.max() > 9000.:
                raise ValueError(f'Unexpected elevations or missing samples in {f}')
            self.tiles.append((grid, x, y, dx, dy))
        if not self.tiles:
            raise FileNotFoundError(f'No geographic DEM tiles in {directory}')
        # Join abutting GLO-30 tiles before interpolation. Adjacent SRTM tiles
        # already share an edge column.
        self.tiles.sort(key=lambda t: t[1])
        tiles = []
        for grid, x, y, dx, dy in self.tiles:
            if tiles:
                old, ox, oy, sx, sy = tiles[-1]
                offset = (x - ox) / dx - old.shape[1]
                if (abs(oy-y) < 1e-7 and abs(dx-sx) < 1e-10 and abs(dy-sy) < 1e-10
                        and old.shape[0] == grid.shape[0] and min(abs(offset), abs(1.+offset)) < 1e-4):
                    tiles[-1] = (np.hstack([old, grid[:, -round(offset):]]), ox, oy, dx, dy)
                    continue
            tiles.append((grid, x, y, dx, dy))
        self.tiles = tiles

    def sample(self, lon, lat):
        a, b = np.broadcast_arrays(np.asarray(lon, dtype=float), np.asarray(lat, dtype=float))
        h = np.full(a.shape, np.nan)
        for grid, x, y, dx, dy in self.tiles:
            i, j = (a - x) / dx, (y - b) / dy
            mask = (i >= -1) & (j >= -1) & (i <= grid.shape[1]) & (j <= grid.shape[0])
            if np.any(mask):
                h[mask] = _grid_height(grid, i[mask], j[mask])
        if np.isnan(h).any():
            raise ValueError('No DEM coverage for one or more points (check N36W004, N36W005)')
        return h[()] if not h.ndim else h

    def local(self, x, y):
        return self.sample(LON + y / EAST, LAT + x / NORTH)


# Aligned cells, 4 m within a few bike lengths of each road and 128 m in
# the distant sierras. Buffer each fine band by at least one parent cell:
# this guarantees a hanging vertex can only land at an edge's midpoint.
X0, X1 = -10240, 26112
Y0, Y1 = -28672, 28672
STEPS = (128, 64, 32, 16, 8, 4)
COAST_PITCH = 8


def _key(x, y):
    return ((x - X0).astype(np.uint32) << 16) | (y - Y0).astype(np.uint32)


def _locate(keys, target):
    idx = np.searchsorted(keys, target)
    idx = np.minimum(idx, len(keys)-1)
    return idx, keys[idx] == target


def _road_points(roads):
    return np.vstack([p[:, :2] for p in roads.values()])


def _cells(roads, shore):
    pts = _road_points(roads)
    if (pts.min(0) <= (X0, Y0)).any() or (pts.max(0) >= (X1, Y1)).any():
        raise ValueError('Ride outside the terrain grid')
    x, y = np.mgrid[X0:X1:128, Y0:Y1:128].astype('i').reshape(2, -1)
    for step, pad in zip(STEPS, (14, 6, 4, 2, 2, 0)):
        assert step == 128 or (x.size and y.size)
        if step == STEPS[-1]:
            yield x, y, step
            break
        # Morphological dilation on sparse feature cells. Masking the centre
        # of a bend only would leave isolated coarse squares on steep banks.
        shapes = ((X1-X0)//step, (Y1-Y0)//step)
        wanted = np.zeros(shapes, dtype=bool)
        for points, radius in ((pts, pad), (shore, min(pad, 2))):
            if not len(points):
                continue
            cells = np.floor((points - (X0, Y0))/step).astype('i')
            indices = np.unique(cells[:, 0] * shapes[1] + cells[:, 1])
            a, b = np.divmod(indices, shapes[1])
            for u in range(-radius, radius+1):
                for v in range(-radius, radius+1):
                    wanted[np.clip(a+u, 0, shapes[0]-1), np.clip(b+v, 0, shapes[1]-1)] = True
        split = wanted[(x-X0)//step, (y-Y0)//step]
        yield x[~split], y[~split], step
        a = x[split]
        b = y[split]
        x = np.concatenate((a, a+step//2, a, a+step//2))
        y = np.concatenate((b, b, b+step//2, b+step//2))


def _topology(roads, shore):
    rows = list(_cells(roads, shore))
    x = np.concatenate([a for a, b, s in rows])
    y = np.concatenate([b for a, b, s in rows])
    size = np.concatenate([np.full(len(a), s, dtype='i') for a, b, s in rows])
    bases = _key(x, y)
    order = bases.argsort()
    x, y, size = x[order], y[order], size[order]
    bases = bases[order]
    keys = np.unique(np.concatenate([bases, _key(x, y+size), _key(x+size, y+size), _key(x+size, y)]))
    edges = ((0,1), (1,2), (2,1), (1,0))

    def midpoint(dx,dy):
        return _key(x+size*dx//2, y+size*dy//2)

    needs_fan = np.zeros(len(x), dtype=bool)
    for dx, dy in edges:
        needs_fan |= _locate(keys, midpoint(dx, dy))[1]
    # Split transition cells into a fan with independent midpoints on each
    # side. Its boundary is identical to both neighbouring tessellations.
    keys = np.union1d(keys, midpoint(1, 1)[needs_fan])
    centre = np.searchsorted(keys, midpoint(1, 1)).astype('i')
    corners = [np.searchsorted(keys, midpoint(*p)).astype('i') for p in ((0,0),(0,2),(2,2),(2,0))]
    total = np.where(needs_fan, 4, 2).astype('i')
    neighbours = []
    for dx, dy in edges:
        mid, exists = _locate(keys, midpoint(dx, dy))
        neighbours.append((mid.astype('i'), exists))
        total += exists
    starts = np.cumsum(total, dtype='i') - total
    faces = np.empty((int(total.sum()), 3), dtype='i')
    base = starts[~needs_fan]
    for k, cols in enumerate(((0,1,2),(0,2,3))):
        faces[base+k] = np.stack([corners[c][~needs_fan] for c in cols], axis=1)
    cursor = starts.copy()
    for j, (mid, exists) in enumerate(neighbours):
        a = corners[j]
        b = corners[(j+1) % 4]
        faces[cursor[needs_fan]] = np.stack([centre[needs_fan], a[needs_fan],
                                              np.where(exists, mid, b)[needs_fan]], axis=1)
        cursor[needs_fan] += 1
        faces[cursor[exists]] = np.stack([centre[exists], mid[exists], b[exists]], axis=1)
        cursor[exists] += 1
    xx = (keys >> 16).astype('i') + X0
    yy = (keys & 65535).astype('i') + Y0
    # Fine vertices only. Coarse cells are always too far from a road.
    near = np.zeros(len(keys), dtype=bool)
    for c in corners+[centre]:
        near[c[needs_fan & (size <= 32)]] = True
    for c in corners:
        near[c[size <= 16]] = True
    return xx, yy, near, faces, bases, starts, size.astype('uint8')


class Ground:
    """Height query for actual terrain triangles, including road cuttings."""

    def __init__(self, workdir):
        with np.load(Path(workdir)/'terrain.npz') as f:
            self.xyz = f['xyz']
            self.faces = f['faces']
            self.keys = f['keys']
            self.starts = f['starts']
            self.sizes = f['sizes']

    @classmethod
    def create(cls, xyz, faces, keys, starts, sizes):
        instance = cls.__new__(cls)
        instance.xyz = xyz
        instance.faces = faces
        instance.keys = keys
        instance.starts = starts
        instance.sizes = sizes
        return instance

    def height(self, x, y, *, triangles=False):
        xx, yy = np.broadcast_arrays(np.asarray(x, dtype=float), np.asarray(y, dtype=float))
        shape = xx.shape
        x = np.clip(xx.ravel(), X0, X1 - 1e-6)
        y = np.clip(yy.ravel(), Y0, Y1 - 1e-6)
        face = np.full(len(x), -1, dtype='i')
        for step in reversed(STEPS):
            unknown = np.flatnonzero(face == -1)
            if not len(unknown):
                break
            corner = _key(np.floor(x[unknown]/step).astype('i')*step,
                          np.floor(y[unknown]/step).astype('i')*step)
            idx, ok = _locate(self.keys, corner)
            ok &= self.sizes[idx] == step
            face[unknown[ok]] = self.starts[idx[ok]]
        if np.any(face == -1):
            raise RuntimeError('Missing terrain cell')
        out = np.zeros(len(x), dtype=float)
        pending = np.arange(len(x))
        for i in range(8):
            if not len(pending):
                break
            # All triangles for a leaf are consecutive and clockwise.
            tri = self.xyz[self.faces[face[pending]+i]]
            origin = tri[:, 0, :]
            b = tri[:, 1, :] - origin
            c = tri[:, 2, :] - origin
            u, v = x[pending] - origin[:, 0], y[pending] - origin[:, 1]
            det = b[:, 0]*c[:, 1] - b[:, 1]*c[:, 0]
            k, l = (u*c[:, 1] - v*c[:, 0])/det, (v*b[:, 0]-u*b[:, 1])/det
            keep = (k >= -1e-7) & (l >= -1e-7) & (k+l <= 1.0000001)
            out[pending[keep]] = (origin[:, 2] + k*b[:, 2] + l*c[:, 2])[keep]
            face[pending[keep]] += i
            pending = pending[~keep]
        if len(pending):
            raise RuntimeError('Missing terrain triangle')
        if triangles:
            return out, self.faces[face]
        return out.reshape(shape) if shape else out[0]


def _smooth(lo, hi, a):
    s = np.clip((a-lo)/(hi-lo), 0., 1.)
    return s*s*(3.-2.*s)


def _buckets(x, y, width):
    pair = _key(np.floor(x/width).astype('i')*width, np.floor(y/width).astype('i')*width)
    order = np.argsort(pair)
    values = pair[order]
    start = np.r_[0, np.flatnonzero(values[1:] != values[:-1])+1, len(x)]
    return {int(values[i]): order[i:j] for i, j in zip(start[:-1], start[1:]) if i != j}


def _road_distance(x, y, roads):
    """Project queries onto 2 m chords, considering overlapping routes.

    Where a bridge crosses another road the lower pavement controls the cut.
    This also prevents tiny profile differences across routes showing through.
    """
    starts = np.concatenate([p[:-1] for p in roads.values()])
    chords = [np.diff(p, axis=0) for p in roads.values()]
    delta = np.concatenate(chords)
    coming = np.concatenate([np.roll(chord,1,axis=0) for chord in chords])
    inv = 1./np.maximum((delta[:, :2]**2).sum(axis=1), 1e-8)
    d = np.full(len(x), np.inf)
    level = np.zeros(len(x))
    width = 48
    points = _buckets(x, y, width)
    segments = _buckets(starts[:, 0], starts[:, 1], width)
    offsets = [(i*65536+j)*width for i in range(-1,2) for j in range(-1,2)]
    for key, indices in points.items():
        nearby = [segments[key+p] for p in offsets if key+p in segments]
        if not nearby:
            continue
        ids = np.concatenate(nearby)
        vx, vy, vz = delta[ids].T
        px, py, pz = starts[ids].T
        qx = x[indices, None] - px
        qy = y[indices, None] - py
        u = np.clip((qx*vx + qy*vy) * inv[ids], 0., 1.)
        squared = (qx-u*vx)**2 + (qy-u*vy)**2
        nearest = squared.argmin(axis=1)
        iii = np.arange(len(indices))
        d[indices] = np.sqrt(squared[iii, nearest])
        if np.any(d[indices] < 10.5):
            # Use the nearest chord of each roadway, not the downhill end of
            # all chords within the safety margin.
            candidate = squared <= 10.5**2
            inside = (u>.00001) & (u<.99999)
            # Include convex joints: the nearest point can be the common
            # endpoint of two chords with no interior perpendicular.
            previous = coming[ids]
            joint = (u<=.00001) & (qx*previous[:,0]+qy*previous[:,1] >= 0.)
            zmin = np.min(np.where(candidate & (inside|joint), pz+u*vz, np.inf), axis=1)
        else:
            zmin = np.inf
        level[indices] = np.minimum(pz[nearest]+u[iii, nearest]*vz[nearest], zmin)
    return d, level


def _shore(dem, segments):
    """OSM shore alignment in the ride area, DEM contour beyond the extract."""
    stations = np.arange(Y0, Y1+1, COAST_PITCH)
    n0 = np.arange(-8500, 8000, 20)
    e0 = np.arange(Y0, Y1+1, 32)
    h = dem.local(n0[None, :], e0[:, None])
    coast = np.interp(stations, e0, n0[(h > .5).argmax(axis=1)])
    # This coast is a gently curving west/east line. A few breakwaters and
    # rock shelves extend behind it. Keep the seaward crossing for those.
    aligned = np.full(len(stations), np.inf)
    for segment in segments:
        for (ax, ay), (bx, by) in zip(segment[:-1], segment[1:]):
            if by == ay:
                continue
            lower = max(0, math.ceil((min(ay, by)-Y0)/COAST_PITCH))
            upper = min(len(stations), math.floor((max(ay, by)-Y0)/COAST_PITCH)+1)
            if lower >= upper:
                continue
            idx = slice(lower, upper)
            projected = ax + (stations[idx]-ay) * ((bx-ax)/(by-ay))
            aligned[idx] = np.minimum(aligned[idx], projected)
    valid = np.isfinite(aligned)
    coast[valid] = aligned[valid]
    # Interpolate small gaps at way endpoints and feather the two edges of
    # the detailed extract into the coarser height field.
    if valid.any():
        known = np.flatnonzero(valid)
        for a, b in zip(known[:-1], known[1:]):
            if 1 < b-a < 50:
                coast[a:b+1] = np.linspace(coast[a], coast[b], b-a+1)
        for i, sign in ((known[0], -1), (known[-1], 1)):
            for j in range(1, 64):
                k = i+j*sign
                if 0 <= k < len(coast):
                    coast[k] += (1.-j/64.)*(coast[i] - coast[k])
    return coast, stations, np.column_stack((coast[valid], stations[valid]))


# Terrain categories are derived from surveyed areas, not from named
# sections of a ride. Keep beach parcels and dry riverbeds distinct.
FIELD, TOWN, ORCHARD, SCRUB, FOREST, BEACH, ROCK, WATER, DRY, LAWN, GREENHOUSE = range(11)
USE = {'residential':TOWN,'industrial':TOWN,'commercial':TOWN,'retail':TOWN,'farmyard':TOWN,
       'construction':DRY,'orchard':ORCHARD,'vineyard':ORCHARD,'forest':FOREST,
       'grass':LAWN,'meadow':LAWN,'greenhouse_horticulture':GREENHOUSE,'farmland':FIELD,
       'allotments':ORCHARD,'plant_nursery':ORCHARD,'quarry':ROCK,'cemetery':LAWN}
NATURE = {'wood':FOREST,'beach':BEACH,'sand':BEACH,'shingle':BEACH,
          'bare_rock':ROCK,'heath':SCRUB,'scrub':SCRUB,'water':WATER,'grassland':LAWN,
          'scree':ROCK,'fell':ROCK,'riverbed':DRY}


def _landuse(path):
    seas, land, buildings = [], [], []
    with open(path, encoding='utf-8') as f:
        for label, tags, pts, ids in map(json.loads, f):
            if len(pts) < 2:
                continue
            natural = tags.get('natural')
            if natural == 'coastline':
                seas.append(xy(pts))
                continue
            if len(pts) < 4 or pts[0] != pts[-1] or tags.get('inner'):
                continue
            if tags.get('building') and tags['building'] not in ('no', 'ruins', 'roof', 'shed', 'garage', 'carport', 'hut'):
                buildings.append((tags, xy(pts)))
                continue
            kind = USE.get(tags.get('landuse'), NATURE.get(natural))
            if kind is None and tags.get('leisure') in ('park','garden','pitch','golf_course'):
                kind = LAWN
            if kind is None:
                continue
            ring = xy(pts)
            ext = np.ptp(ring, axis=0)
            land.append((float(ext[0]*ext[1]), kind, ring))
    # Rasterise the categorical land-use field at 4 m resolution. It is used
    # only during the build; no image is applied to the landscape.
    scale = 4
    ox, oy = -8900, -19500
    field = Image.new('L', (9800, 8200), 255)
    drawer = ImageDraw.Draw(field)
    for _, kind, ring in sorted(land, key=lambda t:-t[0]):
        p = ((ring[:, ::-1]-(oy, ox))/scale).round().astype(int)
        drawer.polygon(list(map(tuple, p.tolist())), fill=kind)
    rolls = np.asarray(field)

    def category(x,y):
        row = np.rint((x-ox)/scale).astype('i')
        col = np.rint((y-oy)/scale).astype('i')
        good = (row>=0) & (col>=0) & (row<rolls.shape[0]) & (col<rolls.shape[1])
        land_type = np.full(len(x), 255, dtype='uint8')
        land_type[good] = rolls[row[good], col[good]]
        return land_type

    return seas, category, buildings


def _height_field(x, y, near, surface, dem, coast, stations, roads):
    shore = x - np.interp(y, stations, coast)
    raw = dem.local(x, y)
    # The measured coast wins over scattered land/water misclassification
    # in 30 m DEM cells, especially on the small beaches east of Torrox.
    beach = surface == BEACH
    raw[beach] = np.minimum(raw[beach], 1.25 + np.maximum(0., shore[beach]) * .063)
    h = np.maximum(raw, np.clip(.22+shore*.04, .2, 1.45))
    h *= _smooth(-2., np.where(beach, 15., 9.), shore)
    h = np.where(shore < 0., np.maximum(-70., .32*shore), h)
    h = np.maximum(h, -.1 - 1.5*np.abs(shore))
    # Cut and fill in a road corridor. Small irregularities in the surface
    # model include trees and roofs, and must not block a street or entrance.
    d = np.full(len(x), np.inf)
    d[near], z = _road_distance(x[near], y[near], roads)
    w = np.minimum(d[near], 48.)
    starts = np.where(surface[near] == TOWN, 10., 8.5)
    pad = np.maximum(0., w-starts)
    limit = .42*pad + .017*pad*pad
    diff = h[near] - z
    eased = np.clip(diff, -limit, limit)
    blend = _smooth(25., 46., w)
    ramp = z + eased - .18
    h[near] = ramp*(1.-blend)+h[near]*blend
    # Short coastal cliffs drop rapidly to the water after the shoulder.
    edge = _smooth(10.5, 15., d) * (shore < 0.)
    h = (1.-edge)*h + edge*np.maximum(-65., shore*.37)
    return h, d, shore


def _cut_check(ground, roads):
    """Verify both carriageway edges against the *triangles* used by UE."""
    for name, road in roads.items():
        normal = np.gradient(road[:, :2], axis=0)
        normal /= np.maximum(np.linalg.norm(normal, axis=1)[:, None], 1.e-7)
        right = normal[:, ::-1] * (-1., 1.)
        sample = road[:, None, :2] + right[:, None, :] * np.array([-4.55,-3.6,-1.7,0.,1.7,3.6,4.55])[None, :, None]
        contacts = 0
        for t in (0., .5, .25, .75):
            point = sample[:-1]*(1.-t) + sample[1:]*t
            height = road[:-1, 2, None]*(1.-t) + road[1:, 2, None]*t
            level, tris = ground.height(point[..., 0], point[..., 1], triangles=True)
            clearance = (height-level.reshape(point.shape[:2])).ravel()
            bad = clearance < .123
            if bad.any():
                reduction = np.zeros(len(ground.xyz))
                np.maximum.at(reduction, tris[bad], (.165-clearance[bad])[:,None])
                ground.xyz[:, 2] -= np.ceil(reduction*100.)*.01
                contacts += int(bad.sum())
        print(f'{name} corrected {contacts} bank contacts over {len(road)} stations', flush=True)


def _colours(x, y, z, faces, surface, shore, distance):
    """Land cover and exposure. UE shades the terrain with its own sun."""
    x = x.astype(float)
    y = y.astype(float)
    # Gradient averaged across triangles. Compute in chunks, avoiding a
    # temporary array of repeated 3D vertices the size of the entire mesh.
    nx, ny, nz = np.zeros((3, len(x)))
    for start in range(0, len(faces), 400000):
        tri = faces[start:start+400000]
        a, b, c = tri.T
        ux, uy, uz = x[c]-x[a], y[c]-y[a], z[c]-z[a]
        vx, vy, vz = x[b]-x[a], y[b]-y[a], z[b]-z[a]
        ax, ay, az = uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx
        if np.any(az <= 0):
            raise ValueError('Non-clockwise terrain triangle')
        for dst, data in ((nx, ax), (ny, ay), (nz, az)):
            # Weight by triangle area so flat plains stay smooth at the
            # boundary between sampling levels.
            dst += np.bincount(tri.ravel(), weights=np.repeat(data, 3), minlength=len(x))
    inv = 1./np.sqrt(np.maximum(nx*nx+ny*ny+nz*nz, 1.e-8))
    nx, ny, nz = nx*inv, ny*inv, nz*inv
    slope = np.sqrt(1.-np.minimum(nz, 1.)**2)
    rng = np.random.default_rng(81567)
    ripple = (np.sin(.016*x+.009*y) + np.sin(.007*x-.012*y))*.5
    # Dry, south-facing rock and cooler north-facing slopes in the Sierra.
    rock = _smooth(.36,.72,slope + .00027*np.maximum(0.,z-810.) + .08*ripple)
    rock[surface == ROCK] = 1.
    lush = np.clip(.42 + .63*nx + .2*ripple + .24*_smooth(480., 900., z), 0., 1.)
    colour = (np.array([158.,141.,88.]) + lush[:,None]*[-80.,-32.,-24.])
    rock_tint = np.array([155.,145.,127.]) + ripple[:,None]*[12.,12.,11.]
    colour += rock[:,None]*(rock_tint-colour)
    # Base sRGB values for the shared vertex-colour material.
    tones = np.array([[158,144,91],[161,145,124],[106,125,63],[106,119,70],
                      [66,101,66],[219,193,151],[157,145,127],[58,128,139],
                      [179,153,112],[109,141,76],[204,206,189]], dtype=float)
    tag = surface != 255
    colour[tag] = tones[surface[tag]]
    orchard = surface == ORCHARD
    colour[orchard] *= (.93 + .11*np.sin(.42*x[orchard]-.21*y[orchard]))[:,None]
    # Low sand/scree beyond the promenade and pale ochre cuttings.
    coast_sand = (shore<9.) & (z<2.) & (distance>10.)
    colour[coast_sand] = tones[BEACH]
    side = (distance<9.) & (surface!=TOWN) & (surface!=BEACH)
    colour[side] = colour[side]*.47 + np.array([181,152,103])*.53
    colour += (.92 + .05*ripple + rng.random(len(x))*.14 - 1.)[:,None]*colour
    # Haze is a mild colour shift (atmospheric fog remains in engine).
    haze = .17*_smooth(800., 1950., z)
    colour += haze[:,None]*(np.array([142.,167.,180.])-colour)
    return np.clip(np.rint(colour), 0, 255).astype('uint8'), np.column_stack((nx,ny,nz))


def _distance_lookup(roads):
    p = _road_points(roads)[::5]
    width = 384
    table = _buckets(p[:, 0], p[:, 1], width)
    entries = {}
    def near(x, y):
        # The block indices used by _buckets are absolute, not origin-relative.
        key = (math.floor(x/width)*width-X0)*65536 + math.floor(y/width)*width-Y0
        if key not in entries:
            grids = [key+(i*65536+j)*width for i in range(-2,3) for j in range(-2,3)]
            ids = [table[k] for k in grids if k in table]
            entries[key] = p[np.concatenate(ids)] if ids else np.empty((0,2))
        grid = entries[key]
        if not len(grid):
            return np.inf
        return np.min((x-grid[:,0])**2+(y-grid[:,1])**2)
    return near


def _number(text, default):
    try:
        v = float(str(text).split()[0].replace(',', '.'))
        return v if math.isfinite(v) else default
    except (ValueError, IndexError):
        return default


def _roofs(buildings, ground, nearest):
    # The detailed scene supplies all houses within 350 m. Keep the dominant
    # footprint in small blocks farther out, preserving village silhouettes.
    clusters = {}
    for tags, ring in buildings:
        centre = (ring.max(0)+ring.min(0))*.5
        x, y = centre
        if not X0 < x < X1 or not Y0 < y < Y1:
            continue
        d2 = nearest(x, y)
        if d2 <= 354**2:
            continue
        edge = np.diff(ring, axis=0)
        vx, vy = edge[np.argmax((edge*edge).sum(axis=1))]
        yaw = math.atan2(vy,vx)
        c, s = math.cos(yaw), math.sin(yaw)
        local = (ring-centre) @ np.array([[c,-s],[s,c]])
        length, width = np.ptp(local, axis=0)
        if min(length,width) < 4. or max(length,width) > 140.:
            continue
        floors = _number(tags.get('building:levels'), 4 if tags['building'] in ('apartments','hotel') else 2)
        height = max(2.85,min(65., _number(tags.get('height'), floors*3.15)))
        pitch = 19 if d2 < 650**2 else 32
        key = (math.floor(x/pitch),math.floor(y/pitch),pitch)
        score = length*width*height
        if key in clusters and score <= clusters[key][0]:
            continue
        clusters[key] = (score,x,y,length,width,height,yaw)
    roofs = np.asarray(sorted(clusters.values(), reverse=True)[:8200], dtype='f')
    if len(roofs) == 0:
        return np.zeros((0,7),dtype='f')
    roofs[:,0] = ground.height(roofs[:,1], roofs[:,2])
    return roofs[roofs[:,0] > .45]


def _trees(ground, category, nearest):
    rng = np.random.default_rng(6355)
    # OSM field parcels, with tree rows visible from neighbouring hillsides.
    # Near vegetation is generated separately with the street-level props.
    good = (ground.xyz[:,2] >= 3.) & (ground.xyz[:,2] < 1450.)
    points = ground.xyz[good]
    kinds = category(points[:,0],points[:,1])
    areas = np.flatnonzero((kinds==ORCHARD) | (kinds==FOREST))
    output = []
    for i in rng.permutation(areas):
        if len(output) >= 6800:
            break
        x, y, _ = points[i]
        d = nearest(x, y)
        if not 122.**2 < d < 930.**2:
            continue
        if kinds[i] == ORCHARD:
            for u,v in ((-4.,-3.),(4.,3.),(12.,9.)):
                output.append((x+u,y+v,2.35+rng.random()*.7))
        else:
            output.append((x,y,3.7+rng.random()*1.3))
    if not output:
        return np.zeros((0,4),dtype='f')
    trees = np.array(output,dtype='f')
    z = ground.height(trees[:,0],trees[:,1])
    return np.column_stack((trees[:,:2],z,trees[:,2])).astype('f')


def build(directory, road_dir, output):
    roads = read_roads(road_dir)
    dem = DEM(directory)
    segments, category, buildings = _landuse(directory/'osm.jsonl')
    coast, stations, detail = _shore(dem, segments)
    print(f'DEM {len(segments)} OSM shoreline ways, {len(detail)} aligned samples', flush=True)
    x, y, near, faces, keys, starts, sizes = _topology(roads, detail)
    print(f'{len(x)} terrain vertices, {len(faces)} triangles, {near.sum()} near vertices', flush=True)
    land = category(x, y)
    z, distance, shore = _height_field(x, y, near, land, dem, coast, stations, roads)
    xyz = np.column_stack((x,y,z))
    g = Ground.create(xyz, faces, keys, starts, sizes)
    _cut_check(g, roads)
    # Five centimetres per vertical unit. Round down so quantisation cannot
    # raise a triangle above a checked road or a retaining wall.
    encoded = np.floor((xyz[:, 2]+100.)*20.)
    if not (0 <= encoded.min() <= encoded.max() <= 65535):
        raise ValueError('Elevation outside the terrain format')
    xyz[:, 2] = encoded*.05-100.
    stage = directory/'terrain.tmp.npz'
    np.savez(stage, xyz=xyz, faces=faces, keys=keys, starts=starts, sizes=sizes)
    stage.replace(directory/'terrain.npz')
    print(f'Ground ready in {directory}, relief {xyz[:,2].min():.1f} to {xyz[:,2].max():.1f} m', flush=True)

    colours, normals = _colours(x,y,xyz[:,2],faces,land,shore,distance)
    nearest = _distance_lookup(roads)
    roofs = _roofs(buildings, g, nearest)
    trees = _trees(g, category, nearest)
    samples = np.empty(len(x), dtype=[('x','<i2'), ('y','<i2'), ('z','<u2'),
                                        ('rgb','u1',3), ('normal','i1',3)])
    samples['x'], samples['y'], samples['z'] = x,y,encoded
    samples['rgb'] = colours
    samples['normal'] = np.rint(normals*127.)
    if (len(x)>2000000 or len(faces)>4000000 or len(roofs)>8200 or len(trees)>6802
            or not np.all(np.isfinite(xyz)) or not np.all(np.isfinite(coast))):
        raise ValueError('Invalid Torrox terrain dimensions')
    with output.open('wb') as stream:
        stream.write(struct.pack('<4s5I',b'TRX1',len(x),len(faces),len(coast),len(roofs),len(trees)))
        samples.tofile(stream)
        # Order triangles by 4 km rendering tile. The shared vertex array
        # keeps perfect seams while allowing Unreal to cull behind the rider.
        x0 = x[faces[:, 0]]
        y0 = y[faces[:, 0]]
        bucket = (x0 // 4096) * 64 + (y0 // 4096)
        faces[bucket.argsort(kind='stable')].astype('<i4',copy=False).tofile(stream)
        coast.astype('<f4').tofile(stream)
        roofs.astype('<f4',copy=False).tofile(stream)
        trees.astype('<f4',copy=False).tofile(stream)
    print(f'{output} {output.stat().st_size} bytes, {len(roofs)} distant roofs and {len(trees)} crowns')


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('workdir', type=Path)
    args.add_argument('--roads', default=ROADS, type=Path)
    args.add_argument('--output', default=ROADS/'torrox-relief.bin', type=Path)
    a = args.parse_args()
    build(a.workdir, a.roads, a.output)
