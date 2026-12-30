"""Representative housing in the unmapped part of Torrox Park only.

Preserve mapped footprints. Place low-rise blocks only along mapped streets
inside residential areas. Reserve the public parks and roads before building.
"""
import json
import numpy as np
from PIL import Image, ImageDraw
from terrain import xy


def terraces(workdir):
    origin = np.array([-1496., -125.])
    space = Image.new('L', (1100, 732))
    draw = ImageDraw.Draw(space)

    def pixel(p):
        return np.rint((p-origin)*2).astype(int)[:, ::-1]

    def polygon(p):
        return [tuple(x) for x in pixel(p).tolist()]

    roads, exclusions = [], []
    with (workdir/'osm.jsonl').open(encoding='utf8') as fp:
        for raw in fp:
            if '-3.94' not in raw or '36.73' not in raw:
                continue
            ref, tags, coords, _ = json.loads(raw)
            if len(coords)<2:
                continue
            pts = xy(coords)
            if np.any(pts.max(0)<origin-30) or np.any(pts.min(0)>origin+[396,580]):
                continue
            street = tags.get('highway')
            if street:
                if street=='residential' or ref=='W29346324':
                    roads.append((ref, pts))
                exclusions.append((pts, 26 if street=='unclassified' else 20))
            elif len(pts)<4 or np.linalg.norm(pts[0]-pts[-1])>1.:
                continue
            elif tags.get('landuse')=='residential' and not tags.get('inner'):
                draw.polygon(polygon(pts), fill=1)
            elif any(key in tags for key in ('building','natural','landuse','tourism','leisure','amenity')):
                exclusions.append((pts, 0))
    for p, width in exclusions:
        if not width:
            draw.polygon(polygon(p), fill=0)
        draw.line(polygon(p), fill=0, width=width or 10, joint='curve')
    occupied = np.asarray(space).copy()
    rng = np.random.default_rng(29346324)
    result = []
    for ref, path in sorted(roads):
        s = np.r_[0., np.cumsum(np.linalg.norm(np.diff(path,axis=0),axis=1))]
        for t in np.arange(7., s[-1]-4., 16.):
            a,b = np.column_stack([np.interp([t-5.,t+5.],s,v) for v in path.T])
            if np.linalg.norm(b-a)<8.:
                continue
            axis = (b-a)/np.linalg.norm(b-a)
            for side in (-1,1):
                inside = side * np.array([-axis[1], axis[0]])
                mid = (a+b)*.5 + inside*rng.uniform(13.,17.)
                width, depth = rng.uniform(5.6,7.4), rng.uniform(4.,5.4)
                ring = mid + np.array([[-1,-1],[1,-1],[1,1],[-1,1]]) @ np.array([axis*width,inside*depth])
                corners = pixel(ring)
                lo,hi = corners.min(0), corners.max(0)
                if np.any(lo<5) or np.any(hi>=np.array(space.size)-5):
                    continue
                x,y = lo
                u,v = hi+1
                hit = Image.new('L',(int(u-x),int(v-y)))
                ImageDraw.Draw(hit).polygon([tuple(q) for q in (corners-lo).tolist()], fill=1)
                if np.any(np.asarray(hit)>occupied[y:v,x:u]):
                    continue
                occupied[y-4:v+4,x-4:u+4]=0
                tags = {'building':'apartments', 'building:levels':'2' if rng.random()<.72 else '3',
                        'roof:shape':'hipped' if rng.random()<.73 else 'flat',
                        'building:colour':'#F7F1DD', 'source':'modelled'}
                result.append((-(len(result)+1),tags,ring))
    return result
