"""Offline layers derived directly from the DRIV mountain scenes (metres east/south).

Kopparen uses Statens vegvesen NVDB and Kartverket DTM1/DOM1, including roof
and canopy estimates. See Route/Kopparen/README.md for sources and licences.
Lyse uses the *modelled* fjord, reservoirs and villages in LyseTerrain/Village,
not a survey of those surroundings. No web requests or runtime dependencies.
"""
import gzip
import math
import re
import struct

import numpy as np


def _rect(centre, axis, length, width):
    u = np.asarray(axis, float) / math.hypot(*axis)
    v = np.array([-u[1], u[0]])
    return [tuple(centre + a*length*u/2 + b*width*v/2)
            for a,b in ((-1,-1),(1,-1),(1,1),(-1,1))]


def _frame(path):
    tangent = np.gradient(path[:, :2], axis=0)
    tangent /= np.linalg.norm(tangent,axis=1)[:,None]
    return tangent, np.column_stack((-tangent[:,1],tangent[:,0]))


def _contours(points, faces, scalar, emit, kind, minimum, hole=None):
    """Trace the positive side of a scalar field on positively wound triangles.

    Join crossings by mesh edge ID, not rounded XY. Keep small offshore islands.
    The caller supplies a negative outside border so every contour closes.
    """
    mask = scalar[faces] > 0
    ids = (mask[:,0] != mask[:,1]) | (mask[:,1] != mask[:,2])
    if not ids.any():
        return
    faces, mask = faces[ids], mask[ids]
    nxt = np.roll(mask,-1,axis=1)
    row = np.arange(len(faces))

    def edges(which):
        idx = np.argmax(which,axis=1)
        a = faces[row,idx]
        b = faces[row,(idx+1)%3]
        return a,b,np.minimum(a,b).astype(np.int64)*len(points)+np.maximum(a,b)

    a,b,start = edges(mask & ~nxt)
    end = edges(~mask & nxt)[2]
    t = scalar[a]/(scalar[a]-scalar[b])
    vertices = points[a]+t[:,None]*(points[b]-points[a])
    follow = dict(zip(start.tolist(),range(len(start))))
    end = end.tolist()
    while follow:
        first,i = follow.popitem()
        loop = [i]
        while end[i] != first:
            i = follow.pop(end[i])
            loop.append(i)
        ring = vertices[loop].astype(float)
        x,y = ring.T
        area = 0.5*(x@np.roll(y,-1)-y@np.roll(x,-1))
        layer = kind if area>0 else hole
        if layer and abs(area) >= minimum:
            emit(layer,list(map(tuple,ring)))


def _ground_patch(x,y):
    """Same lattice as DrivScenery::GroundPatch, sampled in world space."""
    def sample(u,v):
        h = u.astype(np.uint32)*73856093 ^ v.astype(np.uint32)*19349663 ^ 0x9e3779b9
        h = (h ^ (h>>16))*0x7feb352d
        h = (h ^ (h>>15))*0x846ca68b
        return (h ^ (h>>16))/4294967295.
    i,j = np.floor(x),np.floor(y)
    a,b = x-i,y-j
    a,b = a*a*(3-2*a),b*b*(3-2*b)
    return ((1-b)*((1-a)*sample(i,j)+a*sample(i+1,j))+
            b*((1-a)*sample(i,j+1)+a*sample(i+1,j+1)))


def _kopparen_land(routes,emit):
    data = gzip.decompress((routes/'kopparen-land.bin.gz').read_bytes())
    magic,n,f,l,k = struct.unpack_from('<5I',data)
    if magic!=0x314e5346 or len(data)!=20+20*n+12*f+36*l+24*k:
        raise ValueError("Unexpected Kopparen terrain header")
    vertices = np.frombuffer(data,'<f4',5*n,20).reshape(-1,5)
    faces = np.frombuffer(data,'<i4',3*f,20+20*n).reshape(-1,3)
    houses = np.frombuffer(data,'<f4',9*l,20+20*n+12*f).reshape(-1,9)
    trees = np.frombuffer(data,'<f4',6*k,20+20*n+12*f+36*l).reshape(-1,6)
    xy = vertices[:,:2]
    x,y,z,distance,station = vertices.T
    # The packed mesh marks sea vertices with negative station values.
    # Restrict the full 72 km horizon to the visible map area.
    land = np.where((station>=0)&(abs(x+1600)<11700)&(abs(y+2500)<13500),1.,-1.)
    emit('sea',[(-15000,-18000),(13000,-18000),(13000,13000),(-15000,13000)])
    _contours(xy,faces,land,emit,'land',60,'water')
    # Use the same height bands and terrain patches as KopparenLandscape.inl.
    # These are cartographic estimates of vegetation, not surveyed land use.
    grove = _ground_patch(x*.0024,y*.0038)
    _contours(xy,faces,np.minimum.reduce([land,(340-z)/120,(z-2)/25,.51-grove]),
              emit,'forest',1800)
    _contours(xy,faces,np.minimum.reduce([land,(145-z)/60,(z-1.5)/20,grove-.65]),
              emit,'field',2000)
    urban = np.minimum.reduce([land,(850-station)/100,(140-distance)/100])
    _contours(xy,faces,urban,emit,'urban',500)
    # Nearby canopy clusters, from the actual game tree positions.
    theta = np.arange(8)*(2*np.pi/8)
    disc = np.c_[np.cos(theta),np.sin(theta)]
    for tx,ty,h,s,side,d in trees:
        radius = min(h*.65,d-4.5,10.)
        if radius>3 and s>100:
            emit('forest',list(map(tuple,disc*radius+[tx,ty])))
    # Use the measured DTM surface for contour lines at the exposed summit.
    # Clip the lines to the summit area without artificially closing them.
    summit = np.where((abs(x+3300)<2500)&(abs(y+3950)<3900),z,0.)
    zface = summit[faces]
    lower,upper = zface.min(axis=1),zface.max(axis=1)
    def trace(kind,ring):
        line = []
        for pt in ring+[ring[0]]:
            if abs(pt[0]+3300)>1700 or abs(pt[1]+3950)>3100:
                if len(line)>=2:
                    emit(kind,line)
                line = []
            elif not line or math.dist(line[-1],pt)>2.5:
                line.append(pt)
        if len(line)>=2:
            emit(kind,line)
    for height in range(75,501,25):
        crossing = (lower<=height)&(upper>height)
        _contours(xy,faces[crossing],summit-height,trace,'contour',900,'contour')
    return houses


def build_kopparen(routes,emit):
    src = routes.parents[1]/'Source'/'DrivOslo'
    houses = _kopparen_land(routes,emit)
    path = np.loadtxt(routes/'kopparen.csv',delimiter=',')[100:,:2]
    axis,right = _frame(path)
    def at(row,offset):
        return path[row]+right[row]*offset

    # Link positions are centimetres in the same frame as the route, with
    # the main road already excluded by the original NVDB export.
    streets = (src/'KopparenStreetMap.inl').read_text(encoding='utf8')
    nodes,links = streets.split('FLink Links[]=')
    coords = [(int(x)*.01,int(y)*.01) for x,y in re.findall(r'\{(-?\d+),(-?\d+)\}',nodes)]
    kinds = ('main','street','street','path','path','main','main')
    names = {}
    for first,count,style,name in re.findall(r'\{(\d+),(\d+),(\d+),[^}]+\},\s*// \d+([^\n]*)',links):
        pts = coords[int(first):int(first)+int(count)]
        if len(pts)!=int(count):
            raise ValueError('Incomplete Kopparen side road')
        kind = kinds[int(style)]
        emit(kind,pts)
        name = name.strip()
        if kind!='path' and name and len(pts)>len(names.get(name,())):
            names[name] = pts
    for name,pts in names.items():
        emit('roadname',[pts[len(pts)//2]],name)
    # Distinctive large roofs are explicitly placed in the game.
    landmarks = (src/'KopparenHouses.inl').read_text(encoding='utf8')
    sites = []
    for call in re.findall(r'Special\(([^)]*?),EUse::',landmarks):
        x,y,u,v,_,_,l,w,_ = map(float,call.split(','))
        emit('building',_rect((x,y),(u,v),l,w))
        sites.append((x,y,max(w,l)*.54))
    for x,y,u,v,l,w,h,s,side in houses:
        if s<140 or s>4900 or abs(side)<w/2+6.7:
            continue
        if any(math.hypot(x-cx,y-cy)<r for cx,cy,r in sites):
            continue
        emit('building',_rect((x,y),(u,v),l,w))
    # Fosenhallen and its race exit use a local frame anchored to Langliveien.
    along = axis[0]
    centre = at(0,69.) + 10.*along
    outline = []
    for dx,rx,start in ((57,37,-np.pi/2),(-76,18,np.pi/2)):
        for a in np.linspace(start,start+np.pi,17):
            outline.append(tuple(centre+(dx+rx*np.cos(a))*along+37*np.sin(a)*right[0]))
    emit('sport',outline)
    emit('building',_rect(centre-40*right[0],along,36,5))
    emit('path',[tuple(centre+i*along-48.5*right[0]) for i in (-82,-46)])
    emit('poi',[tuple(centre)],'Fosenhallen')
    emit('path',[tuple(at(row,4.85)) for row in range(0,31,3)])
    emit('poi',[tuple(at(7,9.35))],'Simons pølsebod')
    emit('place',[(-230,-201)],'Botngård')
    emit('lake',[(-1530,-420)],'Bjugnfjorden')
    emit('poi',[tuple(path[2344])],'Parkering')
    emit('poi',[tuple(at(3751,-34.4))],'Kopparlia')
    emit('building',_rect(at(4701,-50.7),(math.cos(.29),math.sin(.29)),15.9,14.8))
    mast = at(4747,35.7)
    shed = mast + (-10.5*math.cos(.2)-2.1*math.sin(.2),-10.5*math.sin(.2)+2.1*math.cos(.2))
    emit('building',_rect(shed,(math.cos(.2),math.sin(.2)),11.4,17.))
    emit('poi',[tuple(mast)],'Radiomasta')
    emit('place',[tuple(path[-1])],'Kopparen')


def _grid(x0,y0,x1,y1,step):
    x,y = np.meshgrid(np.arange(x0,x1+step,step),np.arange(y0,y1+step,step))
    w = x.shape[1]
    a = np.arange(x.size,dtype=np.int32).reshape(x.shape)[:-1,:-1].ravel()
    faces = np.vstack([np.column_stack((a,a+1,a+w+1)),np.column_stack((a,a+w+1,a+w))])
    xy = np.column_stack((x.ravel(),y.ravel())).astype(float)
    edge = np.zeros(x.shape,bool)
    edge[[0,-1],:] = True
    edge[:,[0,-1]] = True
    return xy,faces,edge.ravel()


def _lyse_terrain(path,emit):
    # Map broad hill vegetation and the light, rocky heath using the same
    # large folds and valley floor as LyseTerrain. The near-road altitude is
    # interpolated from the 2 m survey, keeping the tunnel out of the surface.
    step = 40
    xy,faces,edge = _grid(-6600,-6000,23000,22600,step)
    x,y = xy.T
    broad = _ground_patch(.00139*x+.00022*y,.00121*y-.00039*x)
    shoulder = _ground_patch(.0041*x,.0034*y)
    folds = _ground_patch(.0105*x+.0083*y,.0143*y-.0041*x)
    ridge = 724+broad*452+shoulder*170+folds*58
    floor_y = -.12*x+.07*x*np.cos(.0016*x)
    shore = np.maximum(np.abs(y-floor_y)-534-.035*abs(x),x-1300.)
    basin = np.clip((shore+(folds*130.+shoulder*156.)*.54-78.)/790.,0.,1.)
    height = 15+(ridge-15)*basin*basin*(3-2*basin)
    # Spread road elevation into the neighbouring cells. Interpolate
    # overlapping switchbacks by distance, rather than connecting them.
    cols = int((23000+6600)/step)+1
    total = np.zeros_like(x)
    weight = np.zeros_like(x)
    offsets = np.arange(-22,23)
    delta = (offsets[:,None]*cols+offsets[None,:]).ravel()
    for row in range(0,len(path),12):
        if 970<row<1520:
            continue
        px,py,h = path[row]
        ix = delta+round((px+6600)/step)+cols*round((py+6000)/step)
        d2 = (x[ix]-px)**2+(y[ix]-py)**2
        w = (np.maximum(0,1.-d2/875**2)/(1+d2/290**2))**2
        total[ix] += w*h
        weight[ix] += w
    height = (height+total)/(1+weight)
    # The light grey background is left visible on the highest bare rock.
    for layer,score in (
        ('forest',np.minimum((674.-height)/160.,shoulder+.36*broad-.46)),
        ('field',np.minimum((987.-height)/230.,broad+.32*shoulder-.73)),
        ('park',np.minimum((805.-height)/180.,.39-shoulder))):
        score[edge] = -1.
        _contours(xy,faces,score,emit,layer,10000)

    # Fjord floor intersects the game water plane west of the quay.
    xs = np.arange(-6814.,-42.,14.)
    mid = -.12*xs+.07*xs*np.cos(.0016*xs)
    width = 484+.04*np.abs(xs)
    banks = []
    for side in (-1,1):
        ys = mid+side*width
        folds = _ground_patch(.0105*xs+.0083*ys,.0143*ys-.0041*xs)
        banks.append(np.column_stack((xs,ys+side*(21.-24.*folds))))
    emit('water',list(map(tuple,np.vstack((banks[0],banks[1][::-1])))))
    emit('river',[(-220.+8.*math.sin(k*.21),-435.-13.*k) for k in range(59)])
    emit('lake',[(-300.,-83.)],'Lysefjorden')


def _reservoirs(src,path,axis,across,emit):
    # Reuse the in-game placement tests and irregular basin equation.
    text = (src/'LyseTerrain.inl').read_text(encoding='utf8')
    for row,side,length,width in re.findall(
            r'Reservoir\((\d+),(-?[\d.]+),([\d.]+),([\d.]+)\);',text):
        i = int(row)
        length,width = float(length),float(width)
        centre = path[i,:2]+float(side)*across[i]
        q = path[:,:2]-centre
        near = (abs(q@axis[i])<=length*1.22+12)&(abs(q@across[i])<=width*1.22+12)
        if np.linalg.norm(q,axis=1).min()<width*.49 or path[near,2].min()<=path[i,2]-72:
            continue
        # Use the road embankment to clip any bay that folds across a bend.
        extent = math.ceil(length*1.25/6)*6
        xy,faces,edge = _grid(-extent,-extent,extent,extent,6)
        u,v = (xy@axis[i])/length,(xy@across[i])/width
        score = .94-u*u-v*v-.132*np.sin(7*u-2*v)-.085*np.sin(9*v+3*u)
        cols = 2*extent//6+1
        offsets = np.arange(-3,4)
        delta = (offsets[:,None]*cols+offsets[None,:]).ravel()
        for px,py in q[near][::2]:
            if max(abs(px),abs(py))>extent-22:
                continue
            ix = delta+round((px+extent)/6)+cols*round((py+extent)/6)
            d = np.hypot(xy[ix,0]-px,xy[ix,1]-py)
            score[ix] = np.minimum(score[ix],(d-15.)/45.)
        score[edge] = -1.
        _contours(xy+centre,faces,score,emit,'water',225)


def build_lyse(routes,emit):
    src = routes.parents[1]/'Source'/'DrivOslo'
    path = np.loadtxt(routes/'lysebotn.csv',delimiter=',')
    axis,across = _frame(path)
    _lyse_terrain(path,emit)
    _reservoirs(src,path,axis,across,emit)
    # Harbour, quay and ferry match LyseVillage::Harbour. The cabins in
    # LyseVillage use a random offset from 13 to 17 m. Use its midpoint.
    emit('parking',_rect((-67,-8),(1,0),117,16))
    emit('building',_rect((-101,-23),(1,0),50,11.58))
    emit('street',[(-119,-8),(-37,-8),(-12,-8),(0,0)])
    emit('poi',[(-77,-8)],'Ferjekaia')
    emit('place',[tuple(path[77,:2])],'Lysebotn')
    emit('place',[tuple(path[-1,:2])],'Sirdal')
    emit('poi',[tuple(path[970,:2])],'Tunnel')
    emit('poi',[tuple(path[1520,:2])],'Tunnel')
    top = int(path[:,2].argmax())
    emit('poi',[tuple(path[top,:2])],f'Høyeste punkt · {round(path[top,2])} m')
    for i in range(len(path)-1):
        hamlet = i<215 or i>len(path)-265
        lodge = i==3750
        if not ((hamlet and i%19==6) or lodge or (not hamlet and i>4210 and i%277==0)):
            continue
        c = path[i,:2]+across[i]*(-15. if lodge or i%2 else 15.)
        if ((path[:,0]-c[0])**2+(path[:,1]-c[1])**2).min()<=122:
            continue
        emit('building',_rect(c,axis[i],22.4 if lodge else 10.74,10.8 if lodge else 6.93))
        if lodge:
            emit('place',[tuple(c)],'Øygardstøl')
