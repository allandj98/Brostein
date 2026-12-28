"""Build compact Delaunay terrain, roof candidates and canopy peaks in game metres.
Usage: python landscape.py townDTM.tif townDOM.tif hillDTM.tif hillDOM.tif regionDTM.tif coastDTM.tif
Kartverket DTM1/DOM1 and DTM resampled to 8 and 24 m. See README for extents in EPSG:25833.
Requires numpy, opencv-python. No image, service or Python dependency at runtime.
"""
from pathlib import Path
import gzip, os, sys, struct
import numpy as np
os.environ["OPENCV_LOG_LEVEL"] = "ERROR"
import cv2 as cv

root = Path(__file__).resolve().parents[2] / "Content" / "DrivData"
rng = np.random.default_rng(483)
cv.setRNGSeed(483)
road = np.loadtxt(root / 'kopparen.csv', delimiter=',')[-4765:]
xy = np.ascontiguousarray(road[:, :2], dtype=np.float32)
axis = np.gradient(xy, axis=0)
axis /= np.linalg.norm(axis, axis=1)[:, None]
right = np.column_stack([-axis[:,1],axis[:,0]])
tree = cv.flann_Index(xy, dict(algorithm=1, trees=2))

def nearest(points):
    points = np.ascontiguousarray(points, dtype=np.float32)
    idx, d2 = tree.knnSearch(points, 1, params=dict(checks=32))
    return idx.ravel(), np.sqrt(d2.ravel())

def ease(x):
    t = np.clip(x,0,1)
    return t*t*(3-2*t)

def width(s):
    return 3.50-.95*ease((s-1320)/64+.5)-.34*ease((s-4208)/36+.5)-.36*ease((s-4472)/36+.5)

def hall(q):
    return q @ np.stack([axis[0],right[0]],axis=1) - [10,69]

def horizon(path):
    # Uncompressed tiled Float32 TIFF from Kartverket's DTM ImageServer.
    # Fully offshore tiles have no byte range in this sparse GeoTIFF.
    data = Path(path).read_bytes()
    assert data[:4] == b'II*\x00'
    ifd = struct.unpack_from('<I',data,4)[0]
    tags = {}
    for i in range(struct.unpack_from('<H',data,ifd)[0]):
        tag,typ,count,value = struct.unpack_from('<HHII',data,ifd+2+i*12)
        tags[tag] = value
    assert [tags[t] for t in (256,257,258,259,277,322,323,339)] == [3000,3000,32,1,1,128,128,3]
    a = np.zeros((3072,3072),'f')
    for i,(ptr,size) in enumerate(zip(*[np.frombuffer(data,'<u4',576,tags[t]) for t in (324,325)])):
        if not size: continue
        assert size==65536
        row,col=divmod(i,24)
        a[row*128:row*128+128,col*128:col*128+128]=np.frombuffer(data,'<f4',16384,ptr).reshape(128,128)
    return np.clip(a[:3000,:3000],0,2000)

def image(i, dims):
    m = cv.imread(sys.argv[i], -1)
    assert m.shape == dims and m.dtype == 'float32'
    return m

# XY origins at top-left pixel centres, metres. Road XY has south-positive Y.
town = image(1,(2200,4500))
mount = image(3,(3850,900))
wide = image(5,(1750,1750))
origin = np.array([244383.49,-7080974.22])
layers = [(town, image(2,town.shape), np.array([240400.5,-7082749.5])-origin),
          (mount, image(4,mount.shape), np.array([240700.5,-7086249.5])-origin)]
base = np.array([235004,-7088996])-origin

outer = horizon(sys.argv[6])
offshore = np.array([205012,-7121988])-origin
summit = np.array([-3335.,-5200.])

def sample(z, p):
    # Avoid OpenCV's signed-short remap dimension limit.
    q = np.resize(p,(((len(p)+511)//512),512,2)).astype('f')
    return cv.remap(z,q,None,cv.INTER_LINEAR,borderMode=cv.BORDER_REPLICATE).ravel()[:len(p)]

def elevation(q):
    z = sample(outer,(q-offshore)/24)
    p = (q-base)/8
    alpha = ease(np.minimum(p,1749-p).min(axis=1)/15)
    z += (sample(wide,p)-z)*alpha
    for dtm,_,offset in layers:
        p = q-offset
        border = np.minimum(p,np.array(dtm.shape[::-1])-1-p).min(axis=1)
        ids = np.flatnonzero(border>0)
        z[ids] += (sample(dtm,p[ids])-z[ids])*ease(border[ids]/8)
    return z

def sites():
    houses, peaks = [], []
    for n,(dtm,dom,offset) in enumerate(layers):
        h = np.clip(dom-dtm,0,35)
        if not n:
            roofs = cv.morphologyEx((h>2.55).astype('uint8'),cv.MORPH_OPEN,np.ones((4,4),np.uint8),iterations=1)
            for c in cv.findContours(roofs,cv.RETR_EXTERNAL,cv.CHAIN_APPROX_SIMPLE)[0]:
                if cv.contourArea(c)<30: continue
                (x,y),(a,b),deg = cv.minAreaRect(c)
                if a<b: a,b,deg = b,a,deg+90
                if not (4<=b<=51 and 6<a<=90 and a<4.8*b and cv.contourArea(c)>.66*a*b): continue
                p = np.array([x-1,y-1])+offset
                theta = np.radians(deg)
                f = np.array([np.cos(theta),np.sin(theta)])
                l,w = np.meshgrid(np.linspace(-.37,.37,7)*a,np.linspace(-.34,.34,5)*b)
                u = (l.ravel()[:,None]*f+w.ravel()[:,None]*[-f[1],f[0]]) + [x-1,y-1]
                samples = sample(h,u)
                height = np.percentile(samples,92)
                if height>19 or np.std(samples)>2.45 or np.min(samples)<1.2: continue
                houses.append([*p,*f,a+.65,b+.65,height])
        # Local maxima where canopy is rough. Keep only the highest point of a plateau.
        blur = cv.GaussianBlur(h,(5,5),.95)
        mx = cv.dilate(blur,np.ones((7,7),np.uint8))
        y,x = np.nonzero((blur==mx)&(blur>2.9)&(blur<27))
        pts = np.column_stack([x,y])+offset
        idx,d = nearest(pts)
        side = ((pts-xy[idx])*right[idx]).sum(axis=1)
        s = idx*2
        xh,yh = hall(pts).T
        keep = ((d>width(s)+2.3)&(d<265)&(dtm[y,x]>.4)&(dtm[y,x]<370)&
                ((abs(xh)>112)|(abs(yh)>52))&((s>85)|(d>75)|(pts[:,1]>12)))
        if n: keep &= s>4410
        else: keep &= s<=4410
        keep &= (d<25)|(rng.random(len(d))<np.minimum(.82,25/(d+1)))
        for a,b,c in [(4040,1,45),(4390,1,45),(4750,-1,46),(2350,1,45),
                      (344,-1,68),(500,1,88),(330,-1,148),(440,1,148),(304,-1,160)]:
            keep &= ~((np.abs(s-a)<40)&(side*b>0)&(d<c))
        peaks.append(np.column_stack([pts,blur[y,x],s,side,d])[keep])
    buildings = np.array(houses)
    i,d = nearest(buildings[:,:2])
    side = ((buildings[:,:2]-xy[i])*right[i]).sum(axis=1)
    lots = np.column_stack([buildings,i*2,side])[(i>=70)&(i<2450)&(d<220)&(d>6)]
    lots = lots[np.argsort(abs(lots[:,-1]))]
    woodland = np.concatenate(peaks)
    ok = np.ones(len(woodland),bool)
    for x,y,u,v,l,b,*_ in lots:
        dx,dy = woodland[:,0]-x,woodland[:,1]-y
        ok &= (abs(dx*u+dy*v)>l*.5+1.3)|(abs(-dx*v+dy*u)>b*.5+1.3)
    woodland = woodland[ok]
    woodland = woodland[np.argsort(woodland[:,-1])]
    print('building candidates, trees by distance',len(lots),np.histogram(woodland[:,-1],[0,20,50,100,200,300])[0])
    return lots,woodland

def grid(dx,reach,low,hi,jitter):
    q = np.mgrid[low[0]:hi[0]:dx,low[1]:hi[1]:dx].reshape(2,-1).T
    if reach:
        q = q[nearest(q)[1]<reach]
    return q + rng.uniform(-dx*jitter,dx*jitter,q.shape)

def coasts(z,offset,metres):
    # Preserve coves and islands even where the inland mesh is coarse.
    land = (z>.45).astype('uint8')
    outlines = cv.findContours(land,cv.RETR_LIST,cv.CHAIN_APPROX_SIMPLE)[0]
    line = np.vstack([cv.approxPolyDP(c,1.25,True).reshape(-1,2) for c in outlines if len(c)>3])
    y,x = np.nonzero((z==cv.dilate(z,np.ones((11,11),np.uint8))) & (z>2.))
    peak = np.column_stack([x,y])
    xy = np.vstack([line,peak])
    if metres==24:
        # Retain local relief behind the first ridge without filling the
        # entire North Sea with underwater triangles.
        xy = xy[(np.linalg.norm(xy*metres+offset-summit,axis=1)<29000)]
    mask = cv.dilate(land,np.ones((3,3),np.uint8)) - land
    y,x = np.nonzero(mask)
    sea = np.column_stack([x,y])[::(4 if metres==24 else 3)]
    return np.vstack([xy,sea])*metres + offset

def terrain():
    clouds = [grid(75,0,base,base+13988,.12),
              grid(25,980,[-4700,-5600],[1200,1000],.20),
              grid(8,130,[-3890,-5330],[280,350],.18),
              grid(3,18,[-3740,-5300],[160,200],.15),
              grid(1.25,0,[-110,-121],[110,50],.13)]
    # Coverage is centred on the summit. 1.5 m cells on the upper road,
    # 24 m coastal detail and progressively wider triangles on the horizon.
    clouds += [grid(1.5,17,[-3600,-5250],[-2890,-4010],.13),
               grid(4,75,[-3530,-5280],[-2900,-4290],.2),
               grid(420,0,offshore+100,offshore+71800,.15),
               coasts(wide,base,8),coasts(outer,offshore,24)]
    q = grid(151,0,summit-16700,summit+16700,.19)
    clouds.append(q[(np.linalg.norm(q-summit,axis=1)<16600)&
                    (np.min(np.minimum(q-base,base+13992-q),axis=1)<0)])
    # Higher detail at waterlines. Preserve the green verge and both road cuts.
    d = width(np.arange(len(road))*2)[:,None]
    for x in [0,1,-1]:
        clouds.append(xy+right*(d+.15)*x)
        if x: clouds.append(xy+right*(d+1.12)*x)
    q = np.unique(np.round(np.vstack(clouds)*10).astype('int32'),axis=0)*.1
    print('terrain vertices',len(q),flush=True)
    # Delaunay lookup shared by visible terrain, prop anchors and branch roads.
    sub = cv.Subdiv2D((-48000,-48000,96000,96000))
    sub.insert(q.astype('f'))
    tris = sub.getTriangleList().reshape(-1,2)
    vertices,tri = np.unique(tris,axis=0,return_inverse=True)
    tri = tri.reshape(-1,3)
    assert len(tri)<697000 and len(vertices)>100000
    a,b,c = (vertices[tri[:,i]] for i in range(3))
    assert np.all((b[:,0]-a[:,0])*(c[:,1]-a[:,1])-(b[:,1]-a[:,1])*(c[:,0]-a[:,0])>0)
    z = elevation(vertices)
    idx,dist = nearest(vertices)
    s = 2*idx
    delta = vertices-xy[idx]
    t = np.sum(delta*axis[idx],axis=1)
    # Horizontal grade remains on the road mesh. Cut or fill the terrain independently.
    shoulder = dist-width(s)
    high = np.interp(s+t,np.arange(len(road))*2,road[:,2])
    z = np.where(z<.15,-1.6,z)
    z += (high-.112-.15*ease(shoulder+.05)-z)*(1-ease((shoulder-.25)/4.75))
    x,y = hall(vertices).T
    z += (8.30-z)*(1-ease((abs(x)-96)/7))*(1-ease((abs(y)-38)/4))
    # A short sunken footpath crosses under the bridge, fading into the yard.
    across = (1-ease((abs(x+64)-18)/9))*(1-ease((abs(y+48.5)-2.2)/6.1))
    z += (4.58-z)*across
    # Clip only the new ramp and its verges. A nearest-station test alone
    # would cut a trench extending south to the boundary of the DEM.
    ramp = np.minimum(np.hypot(np.maximum(0,abs(x+37)-27),y+69),
                      np.hypot(x+64,np.maximum(0,abs(y+53)-15)))
    ramp = np.minimum(ramp, np.hypot(x+60,y+65))
    z += np.minimum(0,8.28-.67*ease((x+59)/47)-z)*(1-ease((ramp-4.)/14.))
    apron = (1-ease((dist-14)/8))*(1-ease((-x-10)/7))*ease((y+75)/3)
    z += np.minimum(0,high-.1-z)*apron
    # Unused seafloor stations store the distance to land in metres,
    # for shoals and wind lanes. The physical road profile is untouched.
    water = z<0
    coast = cv.distanceTransform((outer<.45).astype('uint8'),cv.DIST_L2,5)
    s[water] = -1-np.rint(sample(coast,(vertices[water]-offshore)/24)*24).astype(int)
    assert np.isfinite(z).all()
    print('mesh',len(vertices),len(tri))
    return np.column_stack([vertices,z,dist,s]),tri

lots,canopy = sites()
verts,faces = terrain()
terrain_file = root/'kopparen-land.bin'
with terrain_file.open('wb') as out:
    out.write(struct.pack('<5I',0x314e5346,len(verts),len(faces),len(lots),len(canopy)))
    for arr,typ in [(verts,'<f4'),(faces,'<i4'),(lots,'<f4'),(canopy,'<f4')]:
        arr.astype(typ).tofile(out)
with (root/'kopparen-land.bin.gz').open('wb') as packed:
    with gzip.GzipFile(filename='', fileobj=packed, mode='wb', compresslevel=6, mtime=0) as out:
        out.write(terrain_file.read_bytes())
