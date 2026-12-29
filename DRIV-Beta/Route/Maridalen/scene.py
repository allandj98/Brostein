"""Deterministic map extraction for the two Oslo rides.
Use python scene.py SOURCE --osm-only, then python roads.py SOURCE SOURCE,
then python scene.py SOURCE DESTINATION. SOURCE contains Oslo.osm.gz and dtm.tiff.
If present, signs.csv contains NVDB road plate data (type 96, NLOD 2.0).
No account, tracking, user identity or OSM edit metadata is exported.
Map data © OpenStreetMap contributors via BBBike, ODbL 1.0.
Terrain data © Kartverket, DTM national relief model, CC BY 4.0.
"""
import gzip, json, sys, html, collections, random, math, csv, re
from pathlib import Path
from math import *
from functools import lru_cache
import cv2
import numpy as np

OSLO_BOUNDS=(10.646,59.926,10.846,60.065)

def parse(src,bounds=OSLO_BOUNDS):
    """Reduce BBBike's XML to an offline WGS84 corridor cache, including water relations."""
    west,south,east,north=bounds
    node={};ways={};data=[];single=[]
    valid=False;tags={}
    keys={'landuse','building','golf','natural','leisure','waterway','tourism','highway','amenity','water','barrier','sport','historic','aeroway','railway','public_transport','bridge','man_made','power'}
    with gzip.open(src,'rb') as f:
        for line in f:
            if line.startswith(b'  <node '):
                ll=line.split(b' lat="')[1]
                lat=float(ll.split(b'"')[0])
                valid=False
                if south<lat<north:
                    lon=float(ll.split(b'lon="')[1].split(b'"')[0])
                    if west<lon<east:
                        node[line.split(b'"')[1]]=(lon,lat)
                        valid=True;tags={}
            elif line.startswith(b'  <way '):break
            elif valid and line.startswith(b'    <tag '):
                k,v=line.decode().split('"')[1:4:2];tags[k]=html.unescape(v)
            elif valid and line.startswith(b'  </node') and tags.keys()&keys:
                single.append((tags,[lon,lat]))
        tags={};ps=[];wid=line.split(b'"')[1]
        for line in f:
            if line.startswith(b'  <way '):
                wid=line.split(b'"')[1]
            elif line.startswith(b'    <nd '):
                p=node.get(line.split(b'"')[1])
                if p:ps.append(p)
            elif line.startswith(b'    <tag ') and ps:
                k,v=line.decode().split('"')[1:4:2];tags[k]=html.unescape(v)
            elif line.startswith(b'  </way'):
                if len(ps)>1:
                    ways[wid]=ps
                    if tags.keys() & keys:data.append((tags,ps))
                tags={};ps=[]
            elif line.startswith(b'  <relation'):break
        members=[]
        for line in f:
            if line.startswith(b'    <member type="way"'):
                id_,role=line.split(b'"')[3:6:2]
                if id_ in ways:members.append((ways[id_],role))
            elif line.startswith(b'    <tag ') and members:
                k,v=line.decode().split('"')[1:4:2];tags[k]=html.unescape(v)
            elif line.startswith(b'  </relation'):
                if members and tags.get('type')=='multipolygon' and tags.keys()&keys:
                    for inner in [False,True]:
                        parts=[ps for ps,role in members if (role==b'inner')==inner]
                        while parts:
                            chain=parts.pop()[:]
                            while chain[0]!=chain[-1]:
                                for i,b in enumerate(parts):
                                    if chain[-1]==b[0]:chain.extend(b[1:])
                                    elif chain[-1]==b[-1]:chain.extend(b[-2::-1])
                                    elif chain[0]==b[-1]:chain[:0]=b[:-1]
                                    elif chain[0]==b[0]:chain[:0]=b[:0:-1]
                                    else:continue
                                    parts.pop(i);break
                                else:break
                            if chain[0]==chain[-1] or (not inner and tags.get('natural')=='water' and len(chain)>30):
                                data.append(({**tags,'inner':inner},chain))
                tags={};members=[]
    return [data,single]

def read_osm(src,bounds=OSLO_BOUNDS):
    cache=src/('osm.json' if bounds==OSLO_BOUNDS else 'osm-'+'-'.join(map(str,bounds))+'.json')
    if cache.exists():return json.loads(cache.read_text(encoding='utf8'))
    osm=parse(src/'Oslo.osm.gz',bounds)
    cache.write_text(json.dumps(osm,separators=(',',':')),encoding='utf8')
    return osm

# UTM 33N in metres, then rotate to the same local frame as Tryvann.
def utm(lon,lat):
    phi=radians(lat);e=.00669437999
    t=tan(phi)**2;c=e/(1-e)*cos(phi)**2
    a=cos(phi)*radians(lon-15)
    n=6378137/sqrt(1-e*sin(phi)**2)
    m=6378137*((1-e/4-3*e**2/64-5*e**3/256)*phi-(3*e/8+3*e**2/32+45*e**3/1024)*sin(2*phi)+(15*e**2/256+45*e**3/1024)*sin(4*phi)-35*e**3/3072*sin(6*phi))
    return (.9996*n*(a+(1-t+c)*a**3/6+(5-18*t+t*t+72*c-58*e/(1-e))*a**5/120)+500000,.9996*(m+n*tan(phi)*(a*a/2+(5-t+9*c+4*c*c)*a**4/24+(61-58*t+t*t+600*c-330*e/(1-e))*a**6/720)))

E0,N0=utm(10.67387,59.952624)
S,C=sin(radians(3.745)),cos(radians(3.745))
def loc(p):
    e,n=utm(*p);e-=E0;n-=N0
    return e*S+n*C,e*C-n*S

def terrain_sampler(src,west=257000,north=6671000,spacing=10):
    dtm=cv2.imread(str(src/'dtm.tiff'),-1)
    assert dtm is not None and dtm.ndim==2 and min(dtm.shape)>1 and spacing>0
    rows,cols=dtm.shape
    def sample(x,y):
        e=E0+x*S+y*C;n=N0+x*C-y*S
        b=max(0,min(cols-1.001,(e-west)/spacing-.5));a=max(0,min(rows-1.001,(north-n)/spacing-.5))
        i=int(a);j=int(b);a-=i;b-=j
        return float((dtm[i,j]*(1-b)+dtm[i,j+1]*b)*(1-a)+(dtm[i+1,j]*(1-b)+dtm[i+1,j+1]*b)*a)
    return sample

def rectangle(poly):
    (x,y),(l,w),angle=cv2.minAreaRect(np.array(poly,np.float32))
    if l<w:l,w,angle=w,l,angle+90.
    return x,y,l,w,radians(angle)

def prepare(osm,nodes):
    features=[];buildings=[];roads=[];points=[];landmarks=[];farm=[]
    for t,p in osm:
        code=0;kind=t.get('highway','');n=t.get('natural','')
        u=t.get('landuse','');name=t.get('name','');b=t.get('building','')
        if name in ('Norsk Teknisk Museum','St. Margaretakirken','Maridalen kirke','Hammeren kraftverk','Ullevaal Stadion'):
            label={'Norsk Teknisk Museum':'MUSEUM','St. Margaretakirken':'RUIN','Maridalen kirke':'CHAPEL','Hammeren kraftverk':'HAMMEREN','Ullevaal Stadion':'STADIUM'}[name]
            x,y,l,w,a=rectangle([loc(q)for q in p])
            if label=='MUSEUM':l,w,a=126.,60.,a+pi
            if label=='RUIN':a+=pi
            landmarks.append((label,x,y,l,w,a))
            continue
        if kind in ('trunk','trunk_link','primary','primary_link','secondary','tertiary','residential','service','unclassified','track','living_street','path','footway','cycleway','pedestrian'):
            roads.append((t,[loc(q) for q in p]))
            continue
        if b and b not in ('no','roof','construction') and len(p)>2 and not t.get('inner'):
            buildings.append((t,rectangle([loc(q)for q in p])))
            continue
        if n in ('wood','scrub') or u=='forest':code=1
        if u in ('farmland','meadow','farmyard','pasture','orchard') or n=='grassland':code=2
        if u in ('residential','retail','commercial','construction','industrial','allotments','railway','depot'):code=9
        if u in ('grass','recreation_ground','village_green') or t.get('leisure') in ('park','pitch','playground','garden'):code=8
        if t.get('amenity')=='parking':code=11
        if n=='water' or t.get('water') or t.get('waterway')=='riverbank':code=7
        if code and len(p)>2:
            poly=[loc(q) for q in p]
            if u=='farmyard':farm.append((name,np.mean(poly,axis=0)))
            features.append((code,poly,t.get('inner',False),name))
    for t,p in nodes:
        if t.get('highway') in ('bus_stop','crossing','street_lamp','traffic_signals','give_way','speed_camera') or t.get('natural')=='tree':
            points.append((t,loc(p)))
    return features,buildings,roads,points,landmarks,farm

def generate(src,out,course,terrain,data,waymarks=(),clearings=(),platforms=None):
    """Optional waymarks use (metres, label, reverse), clearings (x1,y1,x2,y2,width_m)."""
    road_map=src/(course+'.json')
    meta=json.loads(road_map.read_text('utf8'))
    path=np.loadtxt(src/(course+'.csv'),delimiter=',')
    assert np.isfinite(path).all() and path.shape[1]==3
    n=len(path);length=(n-1)*2
    loop=course=='maridalen'
    if loop:assert np.linalg.norm(path[0]-path[-1])<3.
    features,buildings,roads,points,landmarks,farms=data
    spans=meta.get('roads',[[0,length]])
    sections=[(max(0,round(s*.5)),min(n-1,round(e*.5)))for s,e in spans]
    motor=meta.get('motorway') or [0,0]
    start,end=[int(s) for s in motor]
    flags=np.zeros(n,dtype=np.int32)
    width=np.full(n,3.25,dtype=np.float32)
    for s,e,w,h in meta['sections']:
        a=max(0,round(s*.5));b=min(n,round(e*.5))
        width[a:b]=w;flags[a:b]=h
    if end>start:flags[start//2:end//2+1]|=1024
    for s,e,*name in meta.get('tunnels',[]):flags[int(s//2):int(e//2)+1]|=2048
    motor=(flags&1024)>0;tunnel=(flags&2048)>0
    parts=np.zeros(n,dtype=bool)
    for a,b in sections:parts[a:b+1]=True
    v=np.gradient(path,axis=0)
    if loop:v[0]=v[-1]=path[1]-path[-2]
    yaw=np.arctan2(v[:,1],v[:,0]);right=np.array([-np.sin(yaw),np.cos(yaw)]).T
    rng=random.Random(510700+int(loop))
    U=rng.uniform
    rows=[];counts=collections.Counter()
    def prop(k,x,y,z,angle=0.,a=0.,b=0.,c=0.,label='-'):
        row=','.join([str(k)]+[str(round(float(v),3))for v in (x,y,z,angle,a,b,c)]+[label.replace(',',' ')[:45]])
        rows.append(row);counts[k]+=1
    # Nearest sampled station, in a 2 m raster. Raster coordinates are
    # north, east. Image coordinates are columns east and rows north.
    x0,y0=(np.floor(path[:,:2].min(0)/64)*64-1792).astype(int)
    x1,y1=(np.ceil(path[:,:2].max(0)/64)*64+1792).astype(int)
    if loop:y1=max(y1,8960)
    M,N=(x1-x0)//2+2,(y1-y0)//2+2
    def cell(x,y):return round((x-x0)*.5),round((y-y0)*.5)
    def inside(x,y):return x0+4<x<x1-4 and y0+4<y<y1-4
    def pix(q):
        return np.rint((np.asarray(q)[:,[1,0]]-[y0,x0])*.5).astype(np.int32)
    mask=np.ones((M,N),np.uint8)
    pathpx=pix(path[:,:2])
    mask[pathpx[parts,1],pathpx[parts,0]]=0
    dist,lab=cv2.distanceTransformWithLabels(mask,cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
    dist*=2.
    table=np.zeros(lab.max()+1,dtype=np.int32)
    table[lab[pathpx[parts,1],pathpx[parts,0]]]=np.flatnonzero(parts)
    if loop:table[lab[pathpx[0,1],pathpx[0,0]]]=0
    station=table[lab]
    del mask,lab,table
    def side(i,m):return path[i,:2]+m*right[i]
    def at(x,y):return station[cell(x,y)]
    def offset(x,y,i):return (x-path[i,0])*right[i,0]+(y-path[i,1])*right[i,1]
    def gap(x,y):return float(dist[cell(x,y)])
    def radial(x,y,i):return hypot(x-path[i,0],y-path[i,1])
    def edge(i,s):
        if motor[i]:return 18. if s<0 else 7.
        return float(width[i])+(1.9 if flags[i]&32 else .48)
    slopes=np.array([[min(2.15,max(-2.15,terrain(*side(i,14.*s))-p[2])) if not motor[i] else 0. for s in (-1,1)]for i,p in enumerate(path)])
    def roadZ(i,m):
        w=float(width[i])
        return path[i,2]-.072+min(1.,max(0.,(abs(m)-w-.47)/(14.-w-.47)))*slopes[i,int(m>0)]
    def ground_initial(x,y):
        i=at(x,y);g=radial(x,y,i)
        h=path[i,2];t=terrain(x,y)
        if motor[i]:
            # Keep the entire dual carriageway and tunnel cross-section clear.
            d=max(0.,g-edge(i,offset(x,y,i)))
            return h-1.18+min(1.,max(0.,(d-3.)/16))*(t-h+.93)
        if g<9:return h-.36-max(0,7.-g)*.126
        return h-.36+min(1.,(g-9.)/17)*(t-h+.12)
    # Two grade-separated crossings (Husebybakken and Nydalen) require
    # carving the lower deck even where the bridge above is nearer on plan.
    # Reserve every 4 m tile touched by either motorway carriageway as well.
    clearance=None
    if not loop:
        clearance=np.full(((x1-x0)//4+2,(y1-y0)//4+2),np.inf,np.float32)
        for indices,left,right_edge in ((motor,-18,7),(tunnel,-7,7)):
            for offset_m in range(left,right_edge+1,2):
                coords=path[indices,:2]+right[indices]*offset_m
                grid=np.floor((coords-[x0,y0])/4).astype(int)
                for i0 in (0,1):
                    for j0 in (0,1):
                        np.minimum.at(clearance,(grid[:,0]+i0,grid[:,1]+j0),path[indices,2]-.86)
    def ground(x,y):
        z=ground_initial(x,y)
        if clearance is not None:
            z=min(z,float(clearance[round((x-x0)/4),round((y-y0)/4)]))
        return z
    def level(x,y):
        i=at(x,y);d=offset(x,y,i)
        if not motor[i] and radial(x,y,i)<10.4:return roadZ(i,d)
        return ground(x,y)+.07
    land=np.zeros((M,N),np.uint8)
    occupied=np.zeros_like(land)
    lake=np.zeros_like(land)
    for c0 in (9,1,2,8,11,7):
        for code,ps,inner,name in features:
            if c0!=code:continue
            pol=pix(ps)
            if code==7 and name=='Maridalsvannet':
                cv2.fillPoly(lake,[pol],0 if inner else 1)
            if inner and code!=7:continue
            cv2.fillPoly(land,[pol],1 if inner else code)
            if code==11:cv2.fillPoly(occupied,[pol],1)
    land[land==11]=9
    def cover(x,y):return land[cell(x,y)]
    def rect_mask(x,y,l,w,a,pad=0.):
        u=np.array([cos(a),sin(a)])*(l/2+pad)
        v=np.array([-sin(a),cos(a)])*(w/2+pad);q=np.array([x,y])
        cv2.fillPoly(occupied,[pix([q-u-v,q+u-v,q+u+v,q-u+v])],1)
    for t,p in roads:
        if t.get('tunnel')=='yes':continue
        cv2.polylines(occupied,[pix(p)],False,1,1 if t.get('highway') in ('path','footway','track') else 3)
    pads=[]
    for name,x,y,l,w,a in landmarks:
        if not inside(x,y) or gap(x,y)>420:continue
        rect_mask(x,y,l,w,a,2.0)
        base=level(x,y)
        pads.append((x,y,cos(a),sin(a),l*.5,w*.5,base-.1))
        # Optional adjoining pads in the landmark's local coordinate frame,
        # e.g. a sunken terrace projecting out from the building footprint.
        for u,v,du,dv,dz in (platforms or {}).get(name,()):
            p=x+u*cos(a)-v*sin(a);q=y+u*sin(a)+v*cos(a)
            pads.append((p,q,cos(a),sin(a),du*.5,dv*.5,base+dz))
            rect_mask(p,q,du,dv,a,2.)
        # Reserve small vistas to the landmarks, without altering footprints.
        i=at(x,y)
        x1v,y1v=path[i,:2]
        cv2.line(occupied,cell(x1v,y1v)[::-1],cell(x,y)[::-1],1,12 if name in ('CHAPEL','RUIN') else 18)
        if name=='MUSEUM':
            cv2.line(occupied,cell(1455,6061)[::-1],cell(1588,6135)[::-1],1,35)
        prop(30,x,y,base,a,l,w,0.,name)
        print(course,name,'at',int(2*at(x,y)),round(gap(x,y)),round(level(x,y),2))
    def overlaps(x,y,l,w,a):
        for name,h,k,u,v,b in landmarks:
            dx=x-h;dy=y-k;r=a-b
            if abs(dx*cos(b)+dy*sin(b))>u/2+.5*(abs(l*cos(r))+abs(w*sin(r))):continue
            if abs(-dx*sin(b)+dy*cos(b))>v/2+.5*(abs(l*sin(r))+abs(w*cos(r))):continue
            return True
        return False

    # Buildings are inscribed-oriented proxies, clipped back from the road.
    # Test each edge as well as the centre to protect the inside of corners.
    for t,(x,y,l,w,a) in buildings:
        if not inside(x,y):continue
        g=gap(x,y)
        rural=loop and x>1850.
        if g>(260 if rural else 142) or min(l,w)<2.3 or l>164 or g<5.9:continue
        rect_mask(x,y,l,w,a,.8)
        if overlaps(x,y,l,w,a):continue
        i=at(x,y)
        if tunnel[i] or g<(4.8+edge(i,offset(x,y,i))) and l*w<38:continue
        if not rural:
            if g>48 and l*w<95:continue
            if g>72 and l*w<210:continue
            if g>95 and l*w<425:continue
        b=t.get('building')
        small=b in ('shed','garage','hut','cabin','garages') or l*w<45.
        barn=b in ('barn','stable','farm_auxiliary','cowshed') or rural and l*w>320 and b not in ('farm','school')
        block=b in ('apartments','commercial','office','hospital','university','retail','industrial','hotel') or not rural and l*w>365
        k=7 if small else 5 if barn else 6 if block else 4
        h={4:5.35,5:6.6,6:14.3,7:2.85}[k]+U(-.5,.7)
        floors=t.get('building:levels','0')
        if floors.isdigit() and int(floors)>0:h=int(floors)*3.05
        if k==6:h=max(h,8.1)
        scale=1.
        for t0 in (-.5,0,.5):
            p=x+cos(a)*l*t0;q=y+sin(a)*l*t0
            j=at(p,q);m=offset(x,y,j);r=a-yaw[j]
            if abs(m)<.1 or abs((x-path[j,0])*cos(yaw[j])+(y-path[j,1])*sin(yaw[j]))>l*.6+7:continue
            safe=edge(j,m)+(2.55 if k==6 else 1.4)
            scale=min(scale,(abs(m)-safe)/max(.5,abs(sin(r))*l*.5+abs(cos(r))*w*.5))
        if scale<.40:continue
        prop(k,x,y,level(x,y)-.26,a,l*scale,w*scale,min(33.,h))
    # Populate mapped woodland densely, the city sparsely and paddocks
    # outside the growing rows. Deep woods use larger clusters.
    tree_count=0
    def tree(x,y,kind):
        nonlocal tree_count
        if not inside(x,y):return
        i=at(x,y);m=offset(x,y,i)
        g=radial(x,y,i)
        if tunnel[i] or occupied[cell(x,y)] or g<edge(i,m)+1.9:return
        f=cover(x,y)
        if f==7 or kind==3 and g<33 or kind!=3 and g>=33:return
        if kind!=4 and rng.random()>{0:.26,1:.96,2:.004,8:.11,9:.23}.get(f,.14):return
        h=U(9.,19.)
        if kind==3:
            if g>460 and not (loop and 1700<x<5050 and 5650<y<7150):return
            prop(3,x,y,ground(x,y)-1.98,U(0,6.),h+3,U(6.,10.4),rng.randrange(30000))
            return
        if g<9 and f!=1 and kind!=4 and rng.random()<.62:return
        if tree_count>1410:return
        fir=f==1 and rng.random()<.72
        if g<edge(i,m)+3 and rng.random()<.63:h=U(1.4,3.4);fir=False
        k=1 if fir else 2
        prop(k,x,y,level(x,y)-.27,U(0,6.),h,h*U(.135,.245) if h>4 else U(1.,1.7),rng.randrange(30000))
        tree_count+=1
        cv2.circle(occupied,(cell(x,y)[1],cell(x,y)[0]),2,1,-1)
    # Preserve a few unobstructed views of the actual reservoir and islands.
    if loop:
        for xa,ya,xb,yb in [(2600,4900,2960,5660),(3480,4450,3680,5560),(4150,4375,4160,5100),(4700,4830,4280,5100),(4800,5100,4480,5300)]:
            cv2.line(occupied,cell(xa,ya)[::-1],cell(xb,yb)[::-1],1,23)
    for xa,ya,xb,yb,w in clearings:
        cv2.line(occupied,cell(xa,ya)[::-1],cell(xb,yb)[::-1],1,max(1,round(w*.5)))
    for t,(x,y) in points:
        if t.get('natural')=='tree' and inside(x,y) and gap(x,y)<32:tree(x,y,4)
    for step in [U(0.,1.),U(0.,1.)]:
        for i in range(int(step*5.),n,6):
            if not parts[i] or tunnel[i]:continue
            for s in [-1,1]:
                a=edge(i,s)+2.
                if U(0.,1.)<.85:tree(*side(i,s*U(a,a+6)),1)
                if U(0.,1.)<.56:tree(*side(i,s*U(a+6,a+20)),1)
    for x in range(x0+20,x1-20,18):
        for y in range(y0+20,y1-20,18):
            if gap(x,y)<475 or loop and 1680<x<5070 and 5600<y<7170:
                tree(x+U(-7,7),y+U(-7,7),3)
    # Restrict junctions to mapped driveways and road branches with a
    # course node at one end and a non-collinear approach.
    junction=set()
    for t,ps in roads:
        if t['highway'] in ('cycleway','footway','pedestrian','path') or t.get('tunnel')=='yes':continue
        for q in [ps,ps[::-1]]:
            x,y=q[0]
            if not inside(x,y) or gap(x,y)>3.7:continue
            i=at(x,y)
            if motor[i] or tunnel[i] or flags[i]&256:continue
            reach=next((p for p in q[1:] if hypot(p[0]-x,p[1]-y)>6),q[-1])
            dx=reach[0]-x;dy=reach[1]-y;span=hypot(dx,dy)
            if span<3.:continue
            perp=(dx*right[i,0]+dy*right[i,1])/span
            if abs(perp)<.58:continue
            s=1 if perp>0 else -1
            if any((j,s)in junction for j in range(i-4,i+5)):continue
            if inside(*reach) and gap(*reach)<4:continue
            z=path[i,2]-.011
            start_xy=side(i,s*(float(width[i])-.23))
            side_len=min(24.,max(8.,span))
            x2=start_xy[0]+side_len*dx/span;y2=start_xy[1]+side_len*dy/span
            if abs(level(x2,y2)-z)>side_len*.29:continue
            w={'service':3.3,'track':2.85,'residential':4.8}.get(t['highway'],5.5)
            prop(16,*start_xy,z,atan2(dy,dx),side_len,w,level(x2,y2)-z+.06)
            flags[max(0,i-2):i+3]&=~(4 if s<0 else 8)
            junction.add((i,s))
    def plate(i,s,k,a=0,label='-',forward=True,height=2.22,shift=0.):
        if i<0 or i>=n or not parts[i] or tunnel[i]:return
        m=s*(edge(i,s)+(.96 if not flags[i]&32 else -.28)+shift)
        p=side(i,m)
        prop(k,*p,path[i,2]-.08 if motor[i] else level(*p),yaw[i]+(0. if forward else pi),a,height,0.,label)
    for i in range(6,n,17):
        if not parts[i] or tunnel[i] or not (motor[i] or flags[i]&32) or flags[i]&256:continue
        s=1 if i%2 or motor[i] else -1
        p=side(i,s*(edge(i,s)+(.81 if motor[i] else -.33)))
        if not any((j,s)in junction for j in range(i-3,i+4)):prop(15,*p,path[i,2]-.08 if motor[i] else level(*p),yaw[i]-s*pi/2)
    # Route data is offline. Prefer mapped road plates from the public
    # inventory. The OSM fallback adds marked pedestrian crossings and
    # corresponding bus bays where those points are present.
    seen=set()
    def point_sign(x,y,k,code=0,label='-',raw=False):
        if not inside(x,y) or gap(x,y)>18:return
        i=at(x,y);d=offset(x,y,i)
        if tunnel[i] or motor[i] and k not in (10,13):return
        if abs(d)>edge(i,d)+7. or motor[i] and d<0:return
        if k==12 and code==516 and not raw and abs(d)>2.35:return
        s=1 if d>=0 else -1
        if motor[i] and d<3.:return
        if k==12 and code==516:
            flags[i:min(n,i+2)]|=512
            if not raw:s=1
        key=(k,code,s,label)
        if any((key,j) in seen for j in range(i-6,i+7)):return
        seen.add((key,i))
        plate(i,s,k,code,label,s>0,2.68 if k==13 else 2.24)
        if k==11 and not motor[i] and i+4<n and not flags[i]&256:
            pt=side(i+3,s*(edge(i+3,s)+1.8))
            if cover(*pt)!=7:prop(17,*pt,level(*pt),yaw[i+3]+(pi if s<0 else 0))

    if (src/'signs.csv').exists():
        with (src/'signs.csv').open(encoding='utf-8-sig') as f:
            for r in csv.reader(f,delimiter=';'):
                if len(r)<47 or not r[34].startswith('POINT') or not r[43]:continue
                e,north=map(float,r[34].split('(')[1].split(')')[0].split()[:2]);e-=E0;north-=N0
                x,y=e*S+north*C,e*C-north*S
                code=r[43].split()[0].split('.')
                if code[0]=='362' and len(code)>1 and code[1].isdigit():
                    point_sign(x,y,10,int(code[1]),raw=True)
                elif code[0]=='512':point_sign(x,y,11,raw=True)
                elif code[0] in ('109','202','516','206','208'):point_sign(x,y,12,int(code[0]),raw=True)
                elif code[0]=='372':point_sign(x,y,23,raw=True)
                elif code[0]=='729' and r[44] and len(r[44])<22:point_sign(x,y,13,label=r[44].upper(),raw=True)
    if counts[10]==0:
        # Use only limits on mapped through ways, not the limit of an
        # adjoining driveway. Positions are inferred from segment boundaries.
        previous=None;end_previous=-200
        for a,b,val in meta.get('speeds',[]):
            if not val.isdigit():continue
            k=int(val);i=round(a/2)
            if k!=previous or a-end_previous>500:
                j=i if parts[i] else at(*path[i,:2])
                aligned=cos(yaw[j]-yaw[i])>0
                plate(j,1 if aligned else -1,10,k,forward=aligned)
            previous=k;end_previous=b
    if counts[11]==0:
        for t,(x,y) in points:
            if t.get('highway')=='bus_stop':point_sign(x,y,11)
            if t.get('highway')=='crossing' and t.get('crossing')!='unmarked':point_sign(x,y,12,516)
    # A few wayfinding panels are DRIV additions, outside the mapped sign layer.
    if loop:
        for x,y,label,reverse in [(1476,6067,'MARIDALEN',0),(1670,5180,'SKAR',0),(4549,4352,'HAMMEREN',0),(5498,4810,'GAMLE MARIDALSVEI',0),(7908,5940,'SKAR',0),(8173,6030,'MARIDALEN',0),(5311,5482,'MARIDALEN KIRKE',0),(4840,5112,'KIRKERUINEN',0),(1810,5142,'TEKNISK MUSEUM',1)]:
            i=at(x,y)
            if gap(x,y)<105:plate(i,-1 if reverse else 1,24,label=label,forward=not reverse,height=2.61)
    elif course=='ring3':
        for x,y,label in [(-55,15,'SMESTAD'),(-173,3836,'NYDALEN'),(171,4870,'KJELSÅS'),(1460,5845,'TEKNISK MUSEUM')]:
            if inside(x,y) and gap(x,y)<110:plate(at(x,y),1,24,label=label,height=2.72)
    for metres,label,reverse in waymarks:
        plate(round(metres*.5),-1 if reverse else 1,24,label=label,forward=not reverse,height=2.72)
    # Locate small groups of livestock inside open mapped parcels, away
    # from buildings. Fence posts follow the verge profile.
    paddocks=[]
    if loop:
        for name,q in sorted(farms,key=lambda a:a[1][0]):
            if not inside(*q) or gap(*q)>205. or q[0]<2250:continue
            j=at(*q)
            best=None
            for i in range(max(22,j-59),min(n-23,j+60),4):
                if not parts[i] or motor[i] or flags[i]&256:continue
                for s in (-1,1):
                    if any(abs(i-k)<188 for k in paddocks):continue
                    clear=all(cover(*side(a,s*m))==2 and not occupied[cell(*side(a,s*m))]for a in range(i-10,i+11,2)for m in (8,11,14))
                    if not clear:continue
                    score=abs(i-j)+abs(slopes[i,int(s>0)])*14
                    if best is None or score<best[0]:best=score,i,s
            if not best:continue
            _,i,s=best;species=[2,0,1][len(paddocks)%3]
            paddocks.append(i)
            for j in range(i-6,i+7,3):
                m=s*U(7.7,10.5);p=side(j,m)
                prop(8,*p,roadZ(j,m)-.04,yaw[j]+rng.choice([0,pi])+U(-.45,.45),species,rng.random(),rng.random())
            for j in range(i-10,i+11,2):
                m=s*(edge(i,s)+1.9);p=side(j,m);q=side(j+2,m)
                prop(14,*p,level(*p),atan2(*(q-p)[::-1]),math.dist(p,q),level(*q)-level(*p),int(species==2))
            if len(paddocks)>=6:break
    for i in range(18,n,518):
        if not parts[i] or motor[i] or tunnel[i] or flags[i]&256:continue
        for j in range(i,min(n,i+3)):
            s=1 if j%3 else -1
            m=s*(edge(j,s)+.92)
            if cover(*side(j,m))!=7 and not any((a,s)in junction for a in range(j-3,j+4)):
                prop(9,*side(j,m),level(*side(j,m)),yaw[j],rng.random(),rng.random(),rng.random())
    roadrows=[]
    for a,b in sections:
        assert 0<=a<b<n
        for i in range(a,b+1):
            h=int(flags[i])
            for s in [-1,1]:
                if cover(*side(i,s*(edge(i,s)+5)))==1:h|=64 if s<0 else 128
            roadrows.append(f'0,{int(i==a)},{i},{width[i]:.3f},{h},{slopes[i,0]:.3f},{slopes[i,1]:.3f}')
    # Adaptive square terrain tiles: four metres along verges, a denser
    # outline at the shoreline than on open water and a 64 m horizon.
    # Resolve T-junction heights by interpolating along the coarser edge.
    tiles=[]
    def tile(x,y,w):
        cx=x+w//2;cy=y+w//2
        g=gap(cx,cy)
        vistas=loop and 1450<cx<5350 and 4100<cy<7800
        if g>(1536 if loop else 1220) and not vistas:return
        shore=vistas and w>8 and lake[cell(cx,cy)]*4!=sum(int(lake[cell(x+a,y+b)])for a in (0,w)for b in (0,w))
        pad=any(abs(cx-h)<l+w+8 and abs(cy-k)<l+w+8 for h,k,c,s,l,b,z0 in pads)
        if w>4 and (pad or g<19+w*.72 or w>8 and g<51+w*.77 or w>16 and g<155+w*.7 or w>32 and (g<595 or vistas) or shore):
            for a in (0,w//2):
                for b in (0,w//2):tile(x+a,y+b,w//2)
            return
        code=int(cover(cx,cy))
        if g<12 and code==7:code=0
        tiles.append((x,y,w,code))
    for x in range(x0,x1,64):
        for y in range(y0,y1,64):tile(x,y,64)
    @lru_cache(None)
    def z(x,y):
        if lake[cell(x,y)] and gap(x,y)>12:return 148.4
        height=ground(x,y)
        if gap(x,y)>10:
            for h,k,c,s,l,b,z0 in pads:
                dx=x-h;dy=y-k
                off=max(abs(dx*c+dy*s)-l,abs(-dx*s+dy*c)-b)
                if off<10:
                    strength=max(0.,min(1.,(10-off)/6))*min(1.,(gap(x,y)-10.)/6.)
                    height=height*(1-strength)+z0*strength
        return round(height,2)
    tile_height={}
    for x,y,w,code in sorted(tiles,key=lambda a:-a[2]):
        corners=[(x,y),(x+w,y),(x+w,y+w),(x,y+w)]
        for p in corners:
            if p not in tile_height:tile_height[p]=z(*p)
        if w<=4:continue
        for p,q in zip(corners,corners[1:]+corners[:1]):
            mid=((p[0]+q[0])//2,(p[1]+q[1])//2)
            if mid not in tile_height:tile_height[mid]=round((tile_height[p]+tile_height[q])/2,2)
    for x,y,w,code in tiles:
        h=tile_height
        rows.append(f'19,{x},{y},{h[x,y]},{w},{h[x+w,y]},{h[x+w,y+w]},{h[x,y+w]},{code}')
    counts[19]=len(tiles)
    print(course,length,'lines',len(rows)+len(roadrows)+1,'counts',dict(counts),flush=True)
    assert len(rows)+len(roadrows)+1<=300000
    if course in ('maridalen','ring3'):assert counts[30]==(4 if loop else 2)
    header=f'{length},{int(loop)},{start},{end},0,0'
    (out/(course+'-scene.csv')).write_text('\n'.join([header]+roadrows+rows)+'\n',encoding='utf8')

if __name__=='__main__':
    source=Path(sys.argv[1])
    if len(sys.argv)>2 and sys.argv[2]=='--osm-only':
        read_osm(source)
        sys.exit(0)
    out=Path(sys.argv[2]) if len(sys.argv)>2 else source
    out.mkdir(parents=True,exist_ok=True)
    cv2.setNumThreads(2)
    world=prepare(*read_osm(source))
    for name in ('maridalen','ring3'):
        generate(source,out,name,terrain_sampler(source),world)
