"""Oslo background mesh and roof samples. Run from this folder with a scratch directory.
Inputs: oslo.tiff from Kartverket, Oslo.osm.gz (BBBike), see README. Outputs contain
only terrain, land cover and a reduced set of building envelopes.
"""
import json, sys, struct, math
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'Maridalen'))
from roads import local,glob,utm
src=Path(sys.argv[1])
grid=Image.open(src/'oslo.tiff')
assert grid.size==(1600,2000) and grid.tag_v2[33922][3:5]==(240000.,6670000.)
assert grid.tag_v2[33550][:2]==(25.,25.)
terrain=np.array(grid)
# Missing water tiles in WCS have no offsets. Fill those tiles with sea level.
tw,th=grid.tag_v2[322],grid.tag_v2[323]
for i,n in enumerate(grid.tag_v2[325]):
    if n==0:
        y,x=divmod(i,(grid.width+tw-1)//tw)
        terrain[y*th:(y+1)*th,x*tw:(x+1)*tw]=0.
terrain=np.where((terrain>0)&(terrain<900),terrain,0.)
# 60 metre spacing in the shared Gressbanen frame. North varies fastest.
NX,NY=696,546
origin=np.array([-29400.,-14400.])
pitch=60
pts=origin+np.stack(np.meshgrid(np.arange(NX),np.arange(NY)),axis=-1)*pitch
def height(p):
    ec=(glob(p)-[240000.,6670000.])/[25.,-25.]
    ix,iy=np.moveaxis(ec.astype(int),-1,0)
    return terrain[iy.clip(0,1999),ix.clip(0,1599)]
z=height(pts)
assert z.max()<800 and np.isfinite(z).all()
land=Image.new('L',(NX,NY),1)
pens=ImageDraw.Draw(land)
cache=src/'urban.json'
if not cache.exists():
    import scene
    data,_=scene.parse(src/'Oslo.osm.gz',(10.504,59.798,10.932,59.988))
    with cache.open('w',encoding='utf8') as stream:
        json.dump([(t,p) for t,p in data if 'building' in t or 'landuse' in t or 'natural' in t or t.get('highway') in ('primary','trunk','motorway')],stream,separators=(',',':'))
ways=json.loads(cache.read_text('utf8'))
def num(tag,default):
    try:return float(tag.split()[0])
    except (ValueError,IndexError,AttributeError):return default
blocks={}
counts=np.zeros(z.shape,dtype=int)
for attrs,line in ways:
    b=attrs.get('building')
    if b:
        if b in ('shed','garage','roof','carport','garages','hut') or len(line)<4:continue
        # Short buildings can use the local tangent plane.
        a,b0=local(utm(*line[0]))
        if not -16300<a<4260:continue
        lo,la=line[0]
        xys=[(a+(y-la)*111410,b0+(x-lo)*55860) for x,y in line]
        xs,ys=zip(*xys)
        x,y=(min(xs)+max(xs))/2,(min(ys)+max(ys))/2
        i,j=np.rint(([x,y]-origin)/pitch).astype(int)
        counts[j,i]+=1
        edge=max(((r[0]-p[0],r[1]-p[1]) for p,r in zip(xys,xys[1:])),key=lambda t:t[0]**2+t[1]**2)
        yaw=math.atan2(edge[1],edge[0])
        c,s=math.cos(yaw),math.sin(yaw)
        u,v=zip(*[(p*c+q*s,q*c-p*s) for p,q in xys])
        l,w=max(u)-min(u),max(v)-min(v)
        if min(w,l)<5 or max(l,w)>190:continue
        h=num(attrs.get('height'),3.1*num(attrs.get('building:levels'),5 if b in ('apartments','office','commercial','hotel') else 2.4))
        if not 3<h<=140:continue
        # Finer sampling around the old city and the quays.
        k=48 if (x+4150)**2+(y-3700)**2<2600**2 else 92
        if -5260<x<-4780 and 4070<y<4930:continue
        key=(math.floor(x/k),math.floor(y/k),k)
        score=l*w*h
        if key in blocks and score<=blocks[key][0]:continue
        blocks[key]=(score,x,y,yaw,l,w,h)
    elif len(line)>3:
        landuse=attrs.get('landuse')
        tone=2 if landuse in ('residential','retail','commercial','industrial') else 3 if landuse in ('farmland','meadow','grass','recreation_ground') else 4 if attrs.get('natural')=='water' else 0
        if not tone or attrs.get('inner'):continue
        q=(local([utm(*p) for p in line])-origin)/pitch
        pens.polygon([tuple(p) for p in q],fill=tone)
tones=np.array(land)
tones[(counts>0)&(tones!=4)]=2
tones[z<.25]=0
out=here.parents[1]/'Content/DrivData/oslo-horizon.bin'
selected=sorted(blocks.values(),reverse=True)[:15800]
elev=height(np.array([[x,y] for _,x,y,*_ in selected]))
with out.open('wb') as stream:
    stream.write(struct.pack('<4sIII',b'OSL1',NX,NY,len(selected)))
    stream.write((np.round(z*10).astype('<u2')|(tones.astype('<u2')<<13)).tobytes())
    for (_,x,y,yaw,l,w,h),base in zip(selected,elev):
        stream.write(struct.pack('<hhhBBBB',round(x),round(y),round(base*10),round(yaw%math.pi*255/math.pi),round(l),round(w),round(h)))
print(out.name,len(blocks),len(selected),out.stat().st_size, np.bincount(tones.flatten()))
