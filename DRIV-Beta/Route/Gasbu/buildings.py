"""Street frontages, farmsteads and bus platforms from the Hamar OSM extract.

Footprints and business locations are mapped. Colours, glazing divisions,
roof forms and heights are architectural estimates where OSM lacks tags.
Coordinates use DRIV's (forward, right, up) convention, in metres.
"""
import math
import re
from pathlib import Path

import numpy as np


WOOD = (0xEEE6D4, 0xAC4937, 0xDFBC77, 0xF4F0E5, 0x82949C, 0x988673,
        0xA7A59A, 0xE9D6A7, 0xFAF6ED, 0x716C66, 0xFBF6EB)
BARN = (0x963A2E, 0xAF4635, 0x7E3127, 0xAC3F32, 0x98523F)
IRON = (0x47494B, 0x555B60, 0xA35339, 0x64595A, 0x394149, 0x8D4133)
TRIM, SILL, GLASS = 0xFCF6E8, 0xA3A29B, 0x344E5D
FREIGHT = {'warehouse', 'industrial', 'hangar', 'commercial', 'retail', 'sports_centre'}
FARM = {'barn', 'farm_auxiliary', 'stable', 'cowshed'}
SMALL = {'garage', 'garages', 'shed', 'hut', 'service', 'container'}
BLOCK = {'apartments', 'dormitory', 'office', 'hotel', 'civic', 'school', 'public'}
COLOUR = dict(white=0xF0ECE1, brown=0x7F5546, red=0xA43726, black=0x333333,
              yellow=0xEDC06C, grey=0x95989A, gray=0x95989A, green=0x617658)


def tint(tag, fallback):
    return int(tag[1:], 16) if re.fullmatch('#[0-9a-fA-F]{6}', tag) else COLOUR.get(tag, fallback)


def number(tag, fallback):
    m = re.match(r'([0-9]+(?:[.,][0-9]+)?)', tag)
    return float(m[1].replace(',', '.')) if m else fallback


def cross(a, b, c):
    return (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])


def footprint(p, tol):
    """Remove sub-pixel jogs, orient the walls and triangulate concave roofs."""
    v = list(dict.fromkeys(map(tuple, p)))
    while len(v) > 3:
        for i in range(len(v)):
            a, b, c = v[i-2], v[i-1], v[i]
            if abs(cross(a, b, c)) < tol * math.dist(a, c):
                del v[i-1]
                break
        else:
            break
    if len(v) < 3 or len(v) > 160:
        return
    area = sum(cross(v[0], a, b) for a, b in zip(v[1:], v[2:])) / 2
    if abs(area) < 7:
        return
    if area < 0:
        v.reverse()
    ring, faces = list(range(len(v))), []
    while len(ring) > 2:
        for i, k in enumerate(ring):
            a, b = ring[i-2], ring[i-1]
            if cross(v[a], v[b], v[k]) <= 0:
                continue
            if any(cross(v[a], v[b], v[j]) >= 0 and cross(v[b], v[k], v[j]) >= 0 and
                   cross(v[k], v[a], v[j]) >= 0 for j in ring if j not in (a, b, k)):
                continue
            faces.append((a, b, k))
            del ring[i-1]
            break
        else:
            return
    return np.array(v), faces, abs(area)


def nearest(road, pts):
    """Find the nearest 2 m station, using 24 m samples to shortlist."""
    xy = road[:, :2]
    idx = []
    for chunk in np.array_split(pts, max(1, len(pts)//256)):
        d = chunk[:, None, :] - xy[None, ::12, :]
        coarse = np.einsum('ijk,ijk->ij', d, d).argmin(axis=1)*12
        stations = np.clip(coarse[:, None]+np.arange(-12, 13), 0, len(xy)-1)
        fine = chunk[:, None, :] - xy[stations]
        j = np.einsum('ijk,ijk->ij', fine, fine).argmin(axis=1)
        idx.extend(stations[np.arange(len(chunk)), j])
    idx = np.array(idx, dtype=int)
    return idx, np.linalg.norm(xy[idx]-pts, axis=1)


def typeface():
    src = Path(__file__).resolve().parents[2] / 'Source/DrivOslo/OsloStores.inl'
    letters = dict(re.findall(r"""case '([A-Z0-9+&.-])':[^\n]*?return "([/\d]+)";""",
                              src.read_text(encoding='utf8')))
    letters.update({'Å': '003760/1454/293948372829', 'Ø': letters['O']+'/0069',
                    'Æ': '003930/1444/3969/3464/3060', 'É': letters['E']})
    return letters


class Surface:
    """A local drawing plane on a wall or a sign, with depth positive outwards."""
    def __init__(self, tri, centre, normal):
        self.tri = tri
        self.x, self.y = centre
        self.nx, self.ny = normal

    def point(self, u, z, depth=0.):
        return (self.x+self.ny*u+self.nx*depth, self.y-self.nx*u+self.ny*depth, z)

    def panel(self, u, z, w, h, depth, color):
        a, b = u-w*.5, u+w*.5
        l, t = z-h*.5, z+h*.5
        p, q, r, s = (self.point(i, j, depth) for i, j in ((b,l),(a,l),(a,t),(b,t)))
        self.tri(p, q, r, color)
        self.tri(p, r, s, color)

    def box(self, u, z, w, h, depth, thick, color, top=None):
        # Leave out the buried bottom and the back against a wall.
        self.panel(u, z, w, h, depth, color)
        a, b, l, t = u-w*.5, u+w*.5, z-h*.5, z+h*.5
        for m, n in [((a,l),(a,t)),((a,t),(b,t)),((b,t),(b,l))]:
            p, q = self.point(*m, depth), self.point(*n, depth)
            r, s = self.point(*n, depth-thick), self.point(*m, depth-thick)
            c = top if top and m[1] == n[1] else color
            self.tri(p, s, r, c)
            self.tri(p, r, q, c)

    def text(self, letters, label, u, z, w, h, depth, color):
        label = label.upper()
        advances = [5 if ch in ' I.' else 9.4 for ch in label]
        scale = min(w/max(1, sum(advances)), h/12)
        x = -sum(advances)/2
        for ch, adv in zip(label, advances):
            for stroke in letters.get(ch, '').split('/'):
                pts = list(zip(map(int, stroke[::2]), map(int, stroke[1::2])))
                for (a,b), (c,d) in zip(pts, pts[1:]):
                    length = math.hypot(c-a, d-b)
                    if length < .01:
                        continue
                    dx, dy = (c-a)/length*.88, (d-b)/length*.88
                    p, q, r, s = (self.point(u+(x+adv*.5-3+i)*scale, z+(j-4.5)*scale, depth)
                                  for i,j in ((a-dx*.65-dy,b-dy*.65+dx),(c+dx*.65-dy,d+dy*.65+dx),
                                              (c+dx*.65+dy,d+dy*.65-dx),(a-dx*.65+dy,b-dy*.65-dx)))
                    self.tri(p, q, r, color)
                    self.tri(p, r, s, color)
            x += adv


def shell(tri, p, faces, bottom, eave, rise, wall, roof, trim):
    """Split the roof and gable ends at the ridge so the slopes meet exactly."""
    delta = np.roll(p, -1, axis=0) - p
    lengths = np.linalg.norm(delta, axis=1)
    sides = delta / lengths[:, None]
    normals = sides[:, ::-1] * [1., -1.]
    offset = p @ normals[lengths.argmax()]
    half = max(.1, np.ptp(offset)*.5)
    v = (offset-offset.min()-half) / half
    z = eave + rise*(1 - abs(v))
    low = [(*a, bottom) for a in p]
    high = [(*a, h) for a,h in zip(p, z)]

    def ridge(i, j):
        t = v[i] / (v[i]-v[j])
        return (*(p[i]+t*(p[j]-p[i])), eave+rise)

    def fascia(a, b, n):
        # Thin projecting bargeboard following the actual roof slope.
        if math.dist(a,b) < .12:
            return
        u, v = np.asarray(a), np.asarray(b)
        overhang = np.array([n[0]*.22, n[1]*.22, -.012])
        lip = np.array([0., 0., .145])
        left, right = u+overhang, v+overhang
        tri(u,left,right,roof)
        tri(u,right,v,roof)
        tri(left-lip,right-lip,right,TRIM)
        tri(left-lip,right,left,TRIM)

    for i in range(len(p)):
        j = (i+1) % len(p)
        tri(low[i], low[j], high[j], wall)
        tri(low[i], high[j], high[i], wall)
        if rise and v[i]*v[j] < -1e-8:
            tri(high[i], high[j], ridge(i,j), wall)
            if trim:
                fascia(high[i],ridge(i,j),normals[i])
                fascia(ridge(i,j),high[j],normals[i])
        elif trim:
            fascia(high[i],high[j],normals[i])
    for face in faces:
        if not rise or min(v[i] for i in face) >= -1e-8 or max(v[i] for i in face) <= 1e-8:
            tri(*(high[i] for i in face), roof)
            continue
        for side in (1, -1):
            poly = []
            for k, i in enumerate(face):
                j = face[k-1]
                if v[i]*v[j] < -1e-8:
                    poly.append(ridge(i,j))
                if side*v[i] >= -1e-8:
                    poly.append(high[i])
            for a, b in zip(poly[1:], poly[2:]):
                tri(poly[0], a, b, roof)
    return lengths, normals


def chimney(tri, pos, top):
    # A chimney on the ridgeline of detached houses. The stem penetrates
    # the roof slightly so the two surfaces close on either slope.
    for w, bottom, upper, color in [(.65,top-.57,top+1.03,0x854B3B),
                                    (.79,top+1.03,top+1.18,0x42434A)]:
        corners = pos+w*np.array([[-.5,-.5],[.5,-.5],[.5,.5],[-.5,.5]])
        for a,b in zip(corners,np.roll(corners,-1,axis=0)):
            tri((*a,bottom),(*b,bottom),(*b,upper),color)
            tri((*a,bottom),(*b,upper),(*a,upper),color)
    a,b,c,d = [(*q,upper) for q in corners]
    tri(a,b,c,color)
    tri(a,c,d,color)


def stop(tri, road, idx, p, tags, ground, letters):
    tangent = road[min(len(road)-1,idx+4),:2]-road[max(0,idx-4),:2]
    tangent /= max(.01, np.linalg.norm(tangent))
    right = np.array([-tangent[1], tangent[0]])
    dist = (p-road[idx,:2])@right
    normal = right if dist < 0 else -right
    p = p-normal*max(0., 5.15-abs(dist))
    base = float(ground(*p))
    f = Surface(tri, p, normal)
    f.box(0, base+1.3, .075, 3.4, .045, .09, 0x80878A)
    f.panel(0, base+1.3, .075, 3.4, -.045, 0x80878A)
    for direction in (1, -1):
        sign = Surface(tri, p, tangent*direction)
        sign.panel(0, base+2.65, .54, .67, .06, 0x125495)
        sign.panel(0, base+2.70, .44, .44, .072, 0xF8FAF7)
        sign.panel(0, base+2.70, .35, .15, .084, 0x193344)
        for i in (-1, 1):
            sign.panel(i*.105, base+2.605, .055, .055, .095, 0x193344)
        for i in (-1, 0, 1):
            sign.panel(i*.10, base+2.72, .075, .052, .096, 0xEDF5F1)
    label = tags.get('name', '')
    if label:
        width = min(1.55, len(label)*.092+.21)
        f.panel(0, base+2.14, width, .22, .065, 0xFCF8EB)
        f.text(letters, label, 0, base+2.14, width-.08, .17, .083, 0x172C42)
    if tags.get('shelter') == 'yes':
        s = Surface(tri, p-normal*1.35, normal)
        s.box(0, base+2.29, 3.45, .17, 1.3, 1.65, 0x435255, 0x687878)
        s.box(0, base+.48, 2.5, .16, .59, .49, 0xB28B5E)
        for u in (-1.48, 0, 1.48):
            s.box(u, base+.94, .09, 2.62, .08, .12, 0x465357)
        for u in (-.74, .74):
            s.panel(u, base+1.17, 1.42, 1.99, .01, 0x819697)
            s.panel(u, base+1.4, 1.42, .09, .04, 0xDDEDEC)


def sign_style(label):
    name = label.upper()
    for key, color in [('KIWI',0x398929), ('REMA',0x155395), ('JULA',0xB52423),
                       ('BILXTRA',0xB62525), ('RUSTA',0x1A4287), ('PLANTASJEN',0x396548),
                       ('SPAR',0x248754), ('MAMMUT',0x6B3F28), ('GÅSBU',0x79392C)]:
        if key in name:
            return color
    return 0x253B4B


def facade(f, width, base, eave, floors, kind, quality, label, letters, seed):
    """Draw only faces visible from the road, retaining breaks between units."""
    h = eave-base
    barn, utility = kind in FARM, kind in SMALL
    shop = bool(label) or kind in FREIGHT
    trim = TRIM if not shop else 0xABB5BA
    if quality >= 2:
        f.panel(0, base-.08, width, .46, .022, 0x86817C)
        f.panel(0, eave-.12, width, .21, .046, 0x4A4140)
        for side in (-1, 1):
            f.panel(side*(width/2-.069), base+h/2, .135, h, .031, trim)
    if barn or utility:
        w = min(width-.48, 4.2 if barn else 2.8)
        height = min(h-.34, 3.5 if barn else 2.26)
        f.panel(0, base+height/2, w+.19, height+.18, .052, TRIM)
        f.panel(0, base+height/2, w, height, .073, 0x64332B if barn else 0x8A8D89)
        if quality >= 2:
            f.panel(0, base+height/2, .065, height, .095, 0x353A38)
            for i in range(1, 5):
                f.panel(0, base+height*i/5, w, .04, .089, 0x534744)
            if barn:
                n = min(10, int(width/3))
                for i in range(n):
                    f.panel(width*((i+.5)/n-.5), eave-.75, .72, .58, .076, GLASS)
        return
    if label:
        w = min(width-.36, max(4., len(label)*.94))
        height = min(h*.29, 2.0)
        z = eave-height*.68-.15
        f.box(0, z, w, height, .19, .20, sign_style(label))
        f.text(letters, label, 0, z, w*.92, height*.84, .22, 0xFFFCEF)
        f.box(0, base+min(2.6, h*.6), w, .19, 1.09, 1.12, 0x28343A, 0x889093)
    if shop:
        n = max(1, min(14, int(width/3)))
        w = width/n*.87
        height = min(h*.48, 2.48)
        for i in range(n):
            x = width*((i+.5)/n-.5)
            f.panel(x, base+height*.5+.14, w, height, .06, 0x385667)
            if quality >= 2:
                f.panel(x, base+height*.78, w, .09, .093, 0x9EACAC)
                f.panel(x, base+height*.5+.14, .067, height, .093, 0x9EACAC)
        return
    pitch = h/floors
    n = max(1, min(14, int(width/3.18)))
    w = min(width/n*.63, 1.49)
    for level in range(floors):
        z = base+(level+.54)*pitch
        for i in range(n):
            x = width*((i+.5)/n-.5)
            if quality >= 2 and i == n//2 and level == 0 and n >= 3:
                f.panel(x, base+1.1, 1.28, 2.2, .059, trim)
                f.panel(x, base+1.04, 1.07, 2.10, .074, 0x5D3F31)
                f.panel(x, base+1.56, .65, .53, .094, GLASS)
                f.box(x, base+2.35, 1.73, .13, .81, .83, 0x433936)
                continue
            pane = min(1.34, pitch*.48)
            if quality >= 1:
                f.panel(x, z, w+.18, pane+.18, .05, trim)
            f.panel(x, z, w, pane, .078, GLASS if (i+seed+level)%7 else 0x6E8087)
            if quality >= 2:
                f.panel(x, z, .062, pane, .092, trim)
                f.panel(x, z+.18, w, .058, .093, trim)
                f.panel(x, z-pane*.5-.09, w+.26, .087, .13, SILL)


def style(tags, seed, area):
    kind = tags['building']
    floors = 1 if kind in FARM|SMALL|FREIGHT or kind == 'cabin' else (
        3 if kind in BLOCK else 1+(seed%5<3))
    floors = int(np.clip(number(tags.get('building:levels',''), floors), 1, 9))
    facade_colour = WOOD[seed % len(WOOD)]
    roof_colour = IRON[(seed//13) % len(IRON)]
    height = 2.92*floors + .29
    rise = min(3.2, math.sqrt(area)*.21)
    if kind in SMALL:
        height, rise = 2.68, 1.27
    elif kind in FARM:
        facade_colour = BARN[seed % len(BARN)]
        height, rise = 4.55 if area < 165 else 5.85, min(4.1, math.sqrt(area)*.17)
    elif kind in FREIGHT or (area > 720 and kind == 'yes'):
        facade_colour = (0x9DA3A4, 0xD2D0C4, 0x80898C, 0x646D72)[seed % 4]
        height, rise = max(6.3, 3.55*floors), 0.
    elif kind in BLOCK:
        facade_colour = (0xAC6B51, 0xC9C2B3, 0xE5DFCD, 0xBFA489)[seed % 4]
        rise = 0 if floors > 2 else 2.8
    if tags.get('name') in ('Mammuthus', 'Gåsbu Stua'):
        height, rise, facade_colour, roof_colour = 4.3, 2.9, 0x854934, 0x363E41
    if tags.get('roof:shape') == 'flat':
        rise = 0.
    rise = min(7., number(tags.get('roof:height', ''), rise))
    height = max(2.4, min(42., number(tags.get('height', ''), height+rise)-rise))
    return (floors, height, rise, tint(tags.get('building:colour', ''), facade_colour),
            tint(tags.get('roof:colour', ''), roof_colour))


def inside(point, ring):
    """Associate each shop node only with its actual mapped building."""
    x, y = point
    hit = False
    for (a,b),(c,d) in zip(ring, np.roll(ring, 1, axis=0)):
        if (b > y) != (d > y) and x < a+(y-b)*(c-a)/(d-b):
            hit = not hit
    return hit


def build(features, road, ground, tri):
    road = np.asarray(road, dtype=float)
    items, shops, stops = [], [], []
    for code, tags, p, _ in features:
        if not len(p):
            continue
        if tags.get('highway') == 'bus_stop':
            stops.append((p[0], tags))
        if len(p) == 1 and ('shop' in tags or tags.get('amenity') in
                            ('restaurant','cafe','fast_food','fuel','pharmacy','bank')):
            name = tags.get('name') or tags.get('brand')
            if name:
                shops.append((p[0], name))
        kind = tags.get('building')
        if (len(p) < 4 or not kind or kind in ('no','ruins','construction','roof','carport') or
                tags.get('inner') == 'yes' or np.linalg.norm(p[-1]-p[0]) > 1):
            continue
        centre = (p.min(axis=0)+p.max(axis=0))*.5
        if code in {'W28287844','W109938580','W987946525','W303953978','W303953979','W303953980','W303953981','W303953982','W303953985','W690696776'} or np.linalg.norm(centre)<117:
            continue
        items.append((code, tags, p[:-1], centre))

    count = 0
    def emit(a,b,c,rgb):
        nonlocal count
        tri(a,b,c,rgb)
        count += 1

    letters = typeface()
    # Small groups are submitted atomically to avoid partial lettering or shells.
    if stops:
        indices, d = nearest(road, np.array([a for a,t in stops]))
        for j, (p,tags) in enumerate(stops):
            if d[j] < 19 and np.linalg.norm(p) > 350:
                stop(emit, road, indices[j], p, tags, ground, letters)
    if not items:
        return

    indices, distances = nearest(road, np.array([r[3] for r in items]))
    chosen = []
    for i in np.argsort(distances):
        if distances[i] > 515:
            break
        code, tags, ring, centre = items[i]
        size = np.ptp(ring,axis=0)
        dist = max(0., distances[i]-np.linalg.norm(size)*.5)
        if dist > (460 if tags['building'] in FARM or max(size) > 25 else 320):
            continue
        if dist > 205 and tags['building'] in SMALL:
            continue
        result = footprint(ring, .16 if dist < 60 else .45 if dist < 165 else .94)
        if result:
            chosen.append((i, dist, result))
    if not chosen:
        return
    # One terrain pass over all corners; foundation skirts extend to the lowest
    # sample while doors are anchored at the local level of each wall.
    corners = np.vstack([result[0] for i,dist,result in chosen])
    elevations = np.broadcast_to(np.asarray(ground(*corners.T)), (len(corners),))
    shop_xy = np.array([a for a,name in shops]).reshape(-1, 2)
    start, details = 0, []
    for i, dist, (p, faces, area) in chosen:
        code, tags, ring, centre = items[i]
        elevations_i = elevations[start:start+len(p)]
        start += len(p)
        kind = tags['building']
        seed = (int(re.search(r'\d+',code)[0])*2654435761) & 0xffffffff
        floors, height, rise, wall, roof = style(tags, seed, area)
        eave = float(np.median(elevations_i)*.6+elevations_i.max()*.4+height)
        if dist > 155 and len(p) > 6:
            rise = 0.
        if count + len(p)*19 + 20 > 146000:
            break
        lengths, normals = shell(emit, p, faces, elevations_i.min()-2, eave, rise, wall, roof,
                                 bool(rise and dist < 76 and len(p) < 20))
        if (rise and dist < 118 and kind in ('farm','house','cabin','semidetached_house')
                and len(p) == 4 and area > 48 and seed % 5):
            chimney(emit, p.mean(axis=0), eave+rise)
        label = tags.get('name','') if kind in FREIGHT|BLOCK or tags.get('name') == 'Gåsbu Stua' else ''
        if dist < 170 and area > 38:
            for j in np.flatnonzero(np.all(abs(shop_xy-centre) <= np.ptp(ring,axis=0)*.5, axis=1)):
                if inside(shops[j][0], ring):
                    label = shops[j][1]
                    break
        if not label and dist > 137:
            continue
        quality = 2 if dist < 40 else 1 if dist < 81 else 0
        if label:
            quality = max(1, quality)
        visible = []
        for j, width in enumerate(lengths):
            if width < 2.65:
                continue
            k = (j+1)%len(p)
            midpoint = (p[j]+p[k])*.5
            to_road = road[indices[i],:2]-midpoint
            angle = normals[j]@to_road/max(1.,np.linalg.norm(to_road))
            if angle > -.22:
                visible.append((width*(angle+.44), j, midpoint))
        for rank, (_,j,midpoint) in enumerate(sorted(visible, reverse=True)[:1+quality]):
            base = float((elevations_i[j]+elevations_i[(j+1)%len(p)])*.5)
            if eave < base+2.36:
                continue
            title = label if rank == 0 else ''
            if len(title) > 21 and ' - ' in title:
                title = title.split(' - ',1)[0]
            priority = -1 if title else dist + rank*22
            details.append((priority, midpoint, normals[j], lengths[j], base, eave,
                            floors, kind, quality, title, seed))

    for _, pos, normal, width, base, eave, floors, kind, quality, title, seed in sorted(
            details, key=lambda detail: detail[0]):
        packets = []
        f = Surface(lambda *a: packets.append(a), pos, normal)
        facade(f, width, base, eave, floors, kind, quality, title, letters, seed)
        if len(packets)+count <= 150000:
            for packet in packets:
                emit(*packet)
