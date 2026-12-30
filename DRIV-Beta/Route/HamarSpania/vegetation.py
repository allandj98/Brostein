"""Near-field vegetation and beach props for DRIV. Run after terrain.py.

Tree points, rows, shore and groves use OpenStreetMap features. Positions
inside planted polygons are representative, not surveyed individual trees.
"""
import argparse
import json
import math
from pathlib import Path
import struct

import numpy as np
from PIL import Image, ImageDraw
from places import Lane, Packets, typeface, sign_strokes
from terrain import Ground, xy, read_roads, ROADS

PALM, PINE, FRUIT, OLIVE, SCRUB, PARASOL, GATE = range(1,8)
PACK = struct.Struct('<I5f')
# Coverage mask, in two-metre cells in the local north/east reference frame.
def candidates(workdir, roads):
    points = np.vstack([r[:,:2] for r in roads.values()])
    origin = np.floor((points.min(0)-220)/24)*24
    shape = np.ceil((points.max(0)+220-origin)/2).astype(int)
    mask = Image.new('L', tuple(shape[::-1]))
    draw = ImageDraw.Draw(mask)
    def grid(p):
        return [tuple(q) for q in np.rint((p[:,::-1]-origin[::-1])/2).astype(int).tolist()]
    polygons, block, trees, boardwalks, avenues = [], [], [], [], []
    gate = None
    rng = np.random.default_rng(12574)
    for ref,t,c,ids in map(json.loads,(workdir/'osm.jsonl').open(encoding='utf8')):
        natural, use, way = t.get('natural'), t.get('landuse'), t.get('highway')
        if natural == 'tree' or natural == 'tree_row':
            p = xy(c)
            if len(p)>1:
                s = np.r_[0.,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
                p = np.column_stack([np.interp(np.arange(0.,s[-1],8.),s,v) for v in p.T])
            kind = {'palm':PALM,'needleleaved':PINE,'broadleaved':FRUIT}.get(t.get('leaf_type'),0)
            trees.extend((q,kind) for q in p)
            continue
        if len(c)<2: continue
        if ref == 'W546706095':
            gate = xy(c[:2])
        if way:
            p = xy(c)
            if t.get('name') in ('Avenida El Peñoncillo','Avenida Alcalde Antonio Villasclaras Rosas',
                                 'Avenida de Andalucía') and way in ('unclassified','secondary','trunk','primary','tertiary'):
                avenues.append(p)
            if way in ('pedestrian','footway','cycleway') and np.ptp(p,axis=0)[1]>42:
                boardwalks.append(p)
            width = 5 if way in ('trunk','motorway','primary') else 4 if way in ('secondary','tertiary') else 2 if way in ('track','service','path','footway','cycleway') else 3
            block.append((grid(p),width))
            continue
        if c[0]!=c[-1] or len(c)<4: continue
        if t.get('building') or t.get('inner') or natural in ('water','wetland','bare_rock','scree','shingle') or t.get('leisure') in ('swimming_pool','pitch','playground') or use in ('greenhouse_horticulture','reservoir','basin','quarry') or t.get('amenity')=='parking':
            block.append((grid(xy(c)),0))
            continue
        kind = None
        if use=='residential':kind=11
        if use in ('retail','industrial','commercial','construction','cemetery'):kind=13
        if use in ('farmland','farmyard','meadow'):kind=10
        if natural=='wood' or use=='forest': kind=PINE
        if use=='orchard':kind=OLIVE if t.get('trees')=='olive_trees' else FRUIT
        if use=='vineyard' or natural in ('scrub','heath'):kind=SCRUB
        if natural in ('beach','sand'):kind=PARASOL
        if t.get('leisure') in ('park','garden') or use in ('village_green','grass'):kind=8
        if ref=='W79585688':kind=9
        if kind:
            p=xy(c)
            polygons.append((np.prod(np.ptp(p,axis=0)),grid(p),kind))
    for _,p,kind in sorted(polygons,key=lambda a:-a[0]):draw.polygon(p,fill=kind)
    from torrox_park import terraces
    for _,_,p in terraces(workdir):
        draw.polygon(grid(p),fill=255)
        draw.line(grid(np.vstack([p,p[0]])),fill=255,width=3)
    for p,width in block:
        if width:draw.line(p,fill=255,width=width)
        else:draw.polygon(p,fill=255)
    for path in roads.values():
        draw.line(grid(path[:,:2]),fill=255,width=7)
    area=np.asarray(mask)
    del mask,draw
    def lookup(q):
        i,j=np.rint((q-origin)/2).astype('i').T
        return area[i.clip(0,shape[0]-1),j.clip(0,shape[1]-1)]
    # Only seed palms at actual tree positions or alongside mapped promenades
    # backed by a beach. This keeps the exposed coastal cliffs bare.
    for line in boardwalks:
        if line[:,0].min()>0: continue
        s=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(line,axis=0),axis=1))]
        p=np.column_stack([np.interp(np.arange(5.,s[-1],16.),s,v) for v in line.T])
        good=(lookup(p-[14.,0.])==PARASOL)|(lookup(p-[26.,0.])==PARASOL)
        trees.extend((q,PALM) for q in p[good]+[3.7,0.])
    # Documented palm-lined avenues in Peñoncillo and at the entrance to
    # Nerja. Fill gaps only in the planted section, never along the cliffs.
    for line in avenues:
        s=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(line,axis=0),axis=1))]
        samples=np.arange(12.,s[-1]-8.,26.)
        if not len(samples):continue
        def at(stations):
            return np.column_stack([np.interp(stations,s,v) for v in line.T])
        side=(at(samples+3.)-at(samples-3.))[:,::-1]*[-1.,1.]
        side/=np.maximum(np.linalg.norm(side,axis=1)[:,None],.1)
        toward=np.where(side[:,0]<0,-1.,1.)[:,None]
        verge=at(samples)+side*toward*8.45
        good=np.ones(len(samples),bool)
        for step in ([0.,0.],[-1.1,0.],[1.1,0.],[0.,1.1],[0.,-1.1]):
            good&=lookup(verge+step)!=255
        trees.extend((q,PALM) for q in verge[good])
    clear=Image.new('1',tuple(shape[::-1]))
    for path in roads.values():ImageDraw.Draw(clear).line(grid(path[:,:2]),fill=1,width=119)
    near=np.asarray(clear)
    parcels=area[::3,::3]
    x,y=np.where((parcels<=11)&near[::3,::3])
    labels=parcels[x,y]
    # Regular rows in cultivated parcels and looser clusters in woods.
    density=np.array([.37,.0,.69,.87,.72,.43,.13,0.,.42,.70,.30,.09])
    take=rng.random(len(x))<density[labels]
    x,y,labels=x[take],y[take],labels[take]
    crops=(labels==FRUIT)|(labels==OLIVE)
    q=np.column_stack((x,y))*6.+origin
    q+=rng.uniform(-1.,1.,q.shape)*np.where(crops,.4,2.)[:,None]
    q[:,0]+=(y%2)*crops*2.
    good=lookup(q)==labels
    q,labels=q[good],labels[good]
    labels[labels==8]=FRUIT
    labels[labels==9]=PINE
    # Low shrubs in gaps between mapped houses, keeping the buildings visible.
    labels[labels==11]=SCRUB
    labels[labels==0]=12
    trees.extend(zip(q,labels))
    if gate is not None:
        trees.append((gate[0]+(gate[1]-gate[0])/np.linalg.norm(gate[1]-gate[0])*9.,GATE))
    q=np.asarray([x for x,y in trees])
    k=np.asarray([y for x,y in trees],int)
    good=(lookup(q)!=255)|(k==GATE)
    if gate is not None:
        good&=(np.linalg.norm(q-gate[0],axis=1)>21.)|(k==GATE)
    theta=rng.random(len(q))*math.tau
    if gate is not None:
        theta[k==GATE]=math.atan2(*(gate[1]-gate[0])[::-1])
    return q[good],k[good],theta[good],rng.uniform(.78,1.18,len(q))[good]

def build(workdir, road_dir, output):
    roads=read_roads(road_dir)
    q,kind,theta,scale=candidates(workdir,roads)
    ground=Ground(workdir)
    z=ground.height(*q.T)
    kind[kind==0]=np.where(z[kind==0]<22,PALM,FRUIT)
    # Sparse, unclassified upland parcels: retain bare rock on steep slopes.
    # Use surface relief and local exposure to break up vegetation into
    # clusters, rather than imposing a line of trees parallel to the road.
    open_land=kind>=10
    x,y=q[open_land].T
    north=(ground.height(x-3.,y)-ground.height(x+3.,y))/6.
    east=(ground.height(x,y-3.)-ground.height(x,y+3.))/6.
    grade=np.hypot(north,east)
    patch=(np.sin(.036*x+.025*y)+np.cos(.051*x-.012*y)+np.cos(.097*y+.011*x))/3.+north*.66
    green=np.where((grade<.45)&(patch>.31),PINE,np.where((grade<.42)&(patch>-.05),OLIVE,SCRUB))
    green[kind[open_land]==10]=np.where(patch[kind[open_land]==10]>.42,FRUIT,SCRUB)
    # Low exposed parcels by the sea support scattered scrub. Keep the
    # waterline, rock faces, and the driest parts of the hills exposed.
    h=z[open_land]
    green[(h<28.)|(grade>.46)]=SCRUB
    green[(grade>.79)|(patch<-.62)|(h<4.)|((h<28.)&(patch<-.12))]=0
    kind[open_land]=green
    # Beach furniture belongs on flat, dry sand only.
    beach=kind==PARASOL
    high=ground.height(q[beach,0]+1.5,q[beach,1])
    low=ground.height(q[beach,0]-1.5,q[beach,1])
    valid=np.isfinite(z)&(z>.22)&(z<1460)&(kind!=0)
    valid[beach]&=(z[beach]<4.)&(np.abs(high-low)<.4)
    good=np.flatnonzero(valid)
    keys=np.floor(q[good]/3.5).astype(int)
    take=good[np.unique(keys,axis=0,return_index=True)[1]]
    q,z,kind,theta,scale=(arr[take] for arr in (q,z,kind,theta,scale))
    font=typeface()
    sign=sign_strokes('CAMPING EL PINO',font)
    reception=sign_strokes('RECEPCIÓN',font)
    for name,path in roads.items():
        lane=Lane(path)
        pack=Packets(name,lane)
        a,t,d,side=lane.near(q,120.)
        static,stream=[],[[] for _ in range(pack.n)]
        # Height is measured directly on the rendered triangle. Avoid
        # crowns above traffic, even on the inside of the tight turns.
        active=(d>6.8)&(d<113.)
        active&=(d>9.)|(np.abs(lane.z(a,t)-z)<1.7)
        for i in np.flatnonzero(active):
            code=int(kind[i])
            if code==GATE:
                if d[i]<7.8:continue
            if code==PARASOL and d[i]>77:continue
            if code==SCRUB and d[i]>50:continue
            far=d[i]>54 and code not in (GATE,PALM,PARASOL)
            if far and (i%2):continue
            if far or code==GATE:
                static.append((int(q[i,0]//560),int(q[i,1]//560),PACK.pack(code,*q[i],z[i],scale[i],theta[i])))
            else:
                stream[a[i]//80].append((d[i],PACK.pack(code,*q[i],z[i],scale[i],theta[i])))
        static.sort()
        if len(static)>12500:
            stride=math.ceil(len(static)/12500)
            static=[s for j,s in enumerate(static) if j%stride==0 or s[2][0]==GATE]
        data=bytearray(struct.pack('<4s4I',b'DVG1',pack.n,len(static),len(sign),len(reception)))
        data.extend(bytes(4*(pack.n+1)))
        data.extend(sign+reception)
        for _,_,record in static:data.extend(record)
        groups=[[] for _ in range(pack.n)]
        for i,visits in enumerate(pack.revisits):
            for k in visits:groups[k].extend(stream[i])
        for i,group in enumerate(groups):
            struct.pack_into('<I',data,20+4*i,len(data))
            for _,record in sorted(group)[:144]:data.extend(record)
        struct.pack_into('<I',data,20+4*pack.n,len(data))
        (output/(name+'-green.bin')).write_bytes(data)
        print(name,'static',len(static),'streamed',sum(map(len,stream)),'types',np.bincount(kind[active]),'bytes',len(data),flush=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('workdir',type=Path)
    parser.add_argument('--roads',type=Path,default=ROADS)
    parser.add_argument('--output',type=Path)
    args=parser.parse_args()
    build(args.workdir,args.roads,args.output or args.workdir)
