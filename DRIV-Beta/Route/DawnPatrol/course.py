"""Generate DRIV's Oslo Dawn Patrol loop on the same deck as Oslo spesial.

Source roads © OpenStreetMap contributors (ODbL 1.0).
Elevation © Kartverket / DTM (CC BY 4.0). See README for data and commands.
"""
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
BASE = HERE.parent.parent
sys.path.insert(0, str(BASE / 'Route/Maridalen'))
from roads import chain, glob, graph_of, local, path_between, runs, sample, smooth, utm

# Waypoints identify the public roads and the short bicycle-through links in
# central Kolbotn. The club's published route continues to a café. DRIV returns
# to the start island after the descent, so the next lap starts on the same line.
STOPS = [(10.7696794, 59.8887581), (10.7837875, 59.8818437), (10.7974798, 59.8640155),
         (10.8087857, 59.8300394), (10.8053779, 59.8103782), (10.7974913, 59.8103951),
         (10.7942611, 59.8085628), (10.7862797, 59.804471), (10.7712831, 59.798163),
         (10.7623146, 59.7879332), (10.7466858, 59.7837931), (10.7491393, 59.8169032),
         (10.7770367, 59.8364057), (10.7853724, 59.8446378), (10.7904661, 59.8632779),
         (10.7765949, 59.8839439)]
ISLAND = np.array([-5592.483, 5215.5352])
SHARED = 1936
KONG = dict(name='Kongsveien', highway='secondary')


def road_graph(ways):
    links = []
    for tags, xy in ways:
        if tags.get('highway') in (None, 'motorway', 'motorway_link'):
            continue
        if tags.get('bicycle') == 'no' or tags.get('tunnel') == 'yes':
            continue
        # The bollards on Kolbotnveien permit bikes through the centre.
        if tags.get('name') == 'Kolbotnveien':
            tags = {k: v for k, v in tags.items() if k != 'motor_vehicle'}
        links.append((tags, xy))
    graph = graph_of(links)
    for node, edges in graph.items():
        graph[node] = [(d * (1 if t.get('name') == 'Solveien' or t['highway'] != 'residential' else 2),
                        target, t) for d, target, t in edges]
    return [edge for a, b in zip(STOPS, STOPS[1:]) for edge in path_between(graph, a, b)]


def raster(src):
    # WCS omits all-zero open-water tiles. Restore them explicitly before
    # sampling so a sparse TIFF never contributes bogus floats to the coast.
    with Image.open(src / 'dtm.tiff') as im:
        assert im.size == (1000, 2200)
        assert tuple(im.tag_v2[33550][:2]) == (10., 10.)
        assert tuple(im.tag_v2[33922][3:5]) == (259000., 6652000.)
        dtm = np.array(im, dtype=np.float32)
        if 324 in im.tag_v2:
            w, h = im.tag_v2[322], im.tag_v2[323]
            for i, offset in enumerate(im.tag_v2[324]):
                if offset == 0:
                    r, c = divmod(i, (dtm.shape[1] + w - 1) // w)
                    dtm[r*h:(r+1)*h, c*w:(c+1)*w] = 0.
    assert np.isfinite(dtm).all() and dtm.min() > -20. and dtm.max() < 650.
    np.save(src / 'dem.npy', dtm)
    return dtm.astype(float)


def elevation(xy, tags, dtm):
    col, row = ((glob(xy) - [259000, 6652000]) / [10., -10.] - .5).T
    i, j = col.astype(int), row.astype(int)
    assert i.min() >= 0 and j.min() >= 0 and i.max() < 999 and j.max() < 2199
    u, v = col-i, row-j
    z = (1-v)*((1-u)*dtm[j, i]+u*dtm[j, i+1]) + v*((1-u)*dtm[j+1, i]+u*dtm[j+1, i+1])
    for a,b,bridge in runs([t.get('bridge') == 'yes' for t in tags]):
        if bridge:
            # Keep the deck continuous over the railway and coastal streams.
            lo, hi = max(0,a-7), min(len(z)-1,b+7)
            z[lo:hi+1] = np.linspace(z[lo],z[hi],hi-lo+1)
    return smooth(z, 12.5)


def turn(start, direction):
    """Counterclockwise (on a north-up map) circulation around the statue."""
    u = (ISLAND - start[:2]) / np.linalg.norm(ISLAND - start[:2])
    v = np.array([-u[1],u[0]])
    approach = direction[:2] / np.linalg.norm(direction[:2])
    # In X-north, Y-east coordinates the approaching lane is on the right.
    # Ease from the joint centreline to either side of the island.
    t = np.linspace(0,1,80)[:,None]
    w = np.hstack(((1-t)**3,3*t*(1-t)**2,3*t*t*(1-t),t**3))
    sides = [w @ np.array([start[:2], start[:2]+approach*10.8, ISLAND+s*v*12.-u*10.8,
                            ISLAND+s*v*12.]) for s in (1,-1)]
    a = np.linspace(np.pi/2,-np.pi/2,120)[:,None]
    circle = ISLAND + 12.*(np.cos(a)*u + np.sin(a)*v)
    xy = np.vstack([sides[0][:-1],circle,sides[1][-2::-1]])
    dist = chain(xy)
    s = np.linspace(0,dist[-1],round(dist[-1]/2)+1)
    height = np.interp(np.minimum(s,s[-1]-s),[0,16.,24.],[start[2],13.53,13.40])
    return np.c_[sample(xy,s),height]


def geometry(edges, dtm, start):
    # Render a single surface on the shared approach. Pin the first 1936 m to
    # the existing survey from Oslo spesial, down to the last CSV decimal.
    raw = np.vstack([start[-12:,:2], [local(utm(*a)) for a,b,t in edges],local(utm(*edges[-1][1]))])
    # Continue Kongsveien north beyond Solveien for a smooth tangent on return.
    fork = next(i for i,(a,b,t) in enumerate(edges) if a == STOPS[-1])
    extension = raw[12+fork-15:12+fork][::-1]
    raw = np.vstack([raw,extension])
    length = chain(raw)
    s = np.arange(int(length[-1])+1)
    xy = np.column_stack([smooth(v,7.45) for v in sample(raw,s).T])
    d = chain(xy)
    first = np.argmin(np.linalg.norm(xy[:70]-start[-1,:2],axis=1))
    fork_start = round((d[round(length[12+fork])]-d[first])/2)
    fork_end = round((d[round(length[-len(extension)-1])]-d[first])/2)
    stations = np.linspace(d[first],d[round(length[-len(extension)-1])],fork_end+1)
    center = sample(xy,stations)
    ids = np.searchsorted(length,np.interp(stations,d,s),side='right')-13
    tags = [edges[max(0,min(i,len(edges)-1))][2] for i in ids]
    alt = elevation(center,tags,dtm)
    a = np.linspace(1,0,50)
    center[:50] += (a*a*(3-2*a))[:,None]*(start[-1,:2]-center[0])
    alt[:50] += a*a*(3-2*a)*(start[-1,2]-alt[0])
    middle = np.c_[center,alt]
    # Ease Solveien back into the Kongsveien deck. The two lines meet at
    # an acute angle. Use tangents on both roads, then re-station the bend.
    fork_start -= 7
    cut = fork_end - 17
    p, q = middle[cut], middle[fork_start]
    c = np.array([p, p+7*(p-middle[cut-1]), q+7*(middle[fork_start+1]-q), q])
    t = np.linspace(0,1,151)[:,None]
    arc = np.hstack(((1-t)**3,3*t*(1-t)**2,3*t*t*(1-t),t**3)) @ c
    dist = chain(arc)[-1]
    join = sample(arc,np.linspace(0,dist,round(dist/2)+1))
    middle = np.vstack((middle[:cut],join))
    fork_end = len(middle)-1
    tags = tags[:cut] + [tags[cut]]*(len(join)-1) + [KONG]
    # Eliminate folded edge strips on tightly mapped junctions.
    poly = middle[:,:2]
    v = np.diff(poly,axis=0)
    bends = np.where(np.sum(v[1:]*v[:-1],axis=1)<3.94)[0]+1
    influence = np.zeros(len(middle))
    for i in bends:
        if 16<i<len(middle)-17:
            influence[i-16:i+17] = np.maximum(influence[i-16:i+17], np.hanning(33))
    alt_xy = np.column_stack([smooth(u,3.6) for u in poly.T])
    poly += (alt_xy - poly)*influence[:,None]
    # Re-station the changed parts without moving the Kongsveien forks.
    ascent = middle[:fork_start+1]
    rest = middle[fork_start:]
    chain2 = chain(rest)
    s2 = np.linspace(0,chain2[-1],round(chain2[-1]/2)+1)
    tags = tags[:fork_start]+[tags[fork_start+i] for i in np.searchsorted(chain2,s2)]
    middle = np.vstack((ascent[:-1],sample(rest,s2)))
    fork_end = len(middle)-1
    old = middle[:,2].copy()
    blend = np.clip(np.minimum(np.arange(len(middle)),np.arange(len(middle))[::-1])/32.,0,1)
    middle[:,2] = old + (smooth(old,6.)-old)*blend
    middle[-1] = middle[fork_start]
    before_turn = np.vstack((start[:-1],middle,middle[fork_start-1:0:-1],start[::-1]))
    curve = turn(start[0],start[0]-start[1])
    path = np.vstack((before_turn[:-1],curve))
    tags = [KONG]*(len(start)-1) + tags + tags[fork_start-1:0:-1] + [KONG]*(len(start)-1+len(curve))
    assert len(tags) == len(path)
    return path,tags,SHARED+2*fork_start,SHARED+2*fork_end,2*(len(before_turn)-1)


def metadata(path,tags,fork,merge,turn_at):
    length = 2*(len(path)-1)

    def config(i,t):
        if i<16 or 2*i>=turn_at-30: return (3.25,256)
        if abs(2*i-fork)<=14 or abs(2*i-merge)<=14: return (3.52,256)
        if t.get('junction') in ('roundabout','circular'):return (3.52,256)
        if t.get('name') in ('Bekkenstenveien','Ingierstrandveien','Roald Amundsens vei'):
            return (3.00,16)
        if t.get('name') in ('Ljansbrukveien','Gamle Mossevei'):return (3.24,1)
        if t.get('highway') in ('unclassified','residential'):return (2.95,32)
        if t.get('highway')=='tertiary':return (3.25,32)
        return (3.52,33)
    sections = [[2*a,2*b,w,f] for a,b,(w,f) in runs([config(i,t) for i,t in enumerate(tags)])]
    speeds = [[2*a,2*b,v] for a,b,v in runs([t.get('maxspeed') for t in tags]) if v]
    roads = [[0,merge],[turn_at,length]]
    marks = [(0,'Dildonissen'), (SHARED,'Sportsplassen'), (fork,'Solveikrysset')]
    for a,b,name in runs([t.get('name') for t in tags]):
        if name:print(2*a,2*(b-a),name,round(path[a,2],1))
        if name and b-a>80 and name!='Kongsveien':
            display = {'Ekebergveien':'Ekebergveien','Nedre Prinsdals vei':'Hauketo','Skiveien':'Prinsdal',
                       'Kolbotnveien':'Kolbotn','Ingierveien':'Ingierveien','Gamle Mossevei':'Gjersjøen',
                       'Roald Amundsens vei':'Roald Amundsens vei','Bekkenstenveien':'Svartskog',
                       'Ingierstrandveien':'Bekkensten','Ljansbrukveien':'Ljansbrukveien',
                       'Herregårdsveien':'Herregårdsveien','Ljabruveien':'Ljan','Solveien':'Solveien'}
            title=display.get(name)
            if title and title not in [t for i,t in marks]:marks.append((2*a,title))
    for name,x,y in [('Holtet',10.78532,59.88127),('Sæter',10.79968,59.86174),
                     ('Kolbotn stasjon',10.8004,59.8117),('Ingierstrand bad',10.74920,59.81693),
                     ('Bestemorstranda',10.7588,59.8255),('Hvervenbukta',10.77447,59.83472)]:
        i = int(np.argmin(np.linalg.norm(path[:,:2]-local(utm(x,y)),axis=1)))
        marks.append((2*i,name))
    marks.extend([(merge,'Kongsveien'), (turn_at-SHARED,'Sportsplassen'),(turn_at,'Dildonissen'), (length,'Ny runde')])
    return dict(motorway=[],tunnels=[],marks=sorted(marks),roads=roads,sections=sections,speeds=speeds,
                length=length,ascent=round(float(np.maximum(0,np.diff(path[:,2])).sum()),1),
                shared_end=fork,shared_return=merge,roundabout=turn_at)


def main(src):
    ways,_ = json.loads((src/'osm.json').read_text(encoding='utf8'))
    edges = road_graph(ways)
    dtm = raster(src)
    start = np.loadtxt(BASE/'Content/DrivData/ekeberg.csv',delimiter=',')[770:1739]
    path,tags,fork,merge,turn_at = geometry(edges,dtm,start)
    info = metadata(path,tags,fork,merge,turn_at)
    print('Length',info['length'],'ascent',info['ascent'],'junctions',fork,merge,turn_at)
    print('Marks',info['marks'])
    np.savetxt(src/'dawn-patrol.csv',path,fmt='%.4f',delimiter=',')
    (src/'dawn-patrol.json').write_text(json.dumps(info,indent=1,ensure_ascii=False)+'\n',encoding='utf8')

if __name__ == '__main__':
    main(Path(sys.argv[1]))
