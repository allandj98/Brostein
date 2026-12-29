"""Generate the offline DRIV route from the dated public extracts listed in README.md."""
import numpy as np, json, sys, csv, collections, math, random, cv2
from pathlib import Path
from math import *
d=Path(sys.argv[1])
osm,nodes=json.loads((d/'osm.json').read_text('utf8'))
def utm(lon,lat):
    phi=radians(lat)
    e=.00669437999
    t=tan(phi)**2
    c=e/(1-e)*cos(phi)**2
    a=cos(phi)*radians(lon-15)
    n=6378137/sqrt(1-e*sin(phi)**2)
    m=6378137*((1-e/4-3*e**2/64-5*e**3/256)*phi-(3*e/8+3*e**2/32+45*e**3/1024)*sin(2*phi)+(15*e**2/256+45*e**3/1024)*sin(4*phi)-35*e**3/3072*sin(6*phi))
    return (.9996*n*(a+(1-t+c)*a**3/6+(5-18*t+t*t+72*c-58*e/(1-e))*a**5/120)+500000,.9996*(m+n*tan(phi)*(a*a/2+(5-t+9*c+4*c*c)*a**4/24+(61-58*t+t*t+600*c-330*e/(1-e))*a**6/720)))
origin=np.array(utm(10.67387,59.952624));theta=radians(3.745)
R=np.array([[sin(theta),cos(theta)],[cos(theta),-sin(theta)]])
def local(ar):return (np.array(ar)-origin)@R
def glob(ar):return origin+np.array(ar)@R
def loc(p):return local(utm(*p))
dl=d
def read(name):
 return list(csv.reader((dl/name).read_text(encoding='utf-8-sig').splitlines(),delimiter=';'))[1:]
roads=read('veglenkesekvenser-eksport.csv')
def pts(r):return [tuple(map(float,s.split())) for s in r[29].split('(')[1].split(')')[0].split(',')]

out=Path(__file__).resolve().parents[2]/'Content'/'DrivData'
cl=np.loadtxt(out/'tryvann.csv',delimiter=',');cl[:,2]+=139.5
def num(x):return float(x.replace(',','.'))
def road(label,cut=0):
 rows=sorted([r for r in roads if r[11].startswith(label+' ') and r[17]=='K' and r[10]!='Kjørebane' and num(r[19])>=cut],key=lambda r:num(r[19]))
 coords=[]
 for r in rows:
  p=pts(r)
  if len(coords):assert math.dist(coords[-1][:2],p[0][:2])<.3,(label,coords[-1],p[0])
  coords+=p if not coords else p[1:]
 a=np.array(coords)
 a[:,:2]=local(a[:,:2])
 return a
def lengths(a):return np.r_[0,np.linalg.norm(np.diff(a[:,:2],axis=0),axis=1).cumsum()]
def interp(a,S):
 k=lengths(a)
 return np.array([np.interp(S,k,x)for x in a.T]).T
def smooth(p,sigma):
 t=np.arange(-ceil(sigma*3),ceil(sigma*3)+1)
 w=np.exp(-.5*(t/sigma)**2)
 return np.convolve(np.pad(p,len(t)//2,mode='edge'),w/w.sum(),'valid')
def even(a):
 a=interp(a,np.linspace(0,lengths(a)[-1],round(lengths(a)[-1])+1))
 b=np.array([smooth(s,3.4 if i<2 else 9.) for i,s in enumerate(a.T)]).T
 for i in range(3):
  b[:25,i]+=np.linspace(1,0,25)*(a[0,i]-b[0,i])
  b[-25:,i]+=np.linspace(0,1,25)*(a[-1,i]-b[-1,i])
 D=lengths(b)[-1]
 return interp(b,np.linspace(0,D,round(D/2)+1))
def bulb(p,u,r):
 # Smooth, tangent three-arc turnaround fitted inside the wide turning area.
 u=u[:2]/np.linalg.norm(u[:2]);v=np.array([-u[1],u[0]])
 a=pi/3
 result=[]
 for t in np.linspace(0,a,18):result.append([sin(t),1-cos(t)])
 for t in np.linspace(a,-4*pi/3,70):result.append([sqrt(3)-sin(t),cos(t)])
 q=np.array(result)
 q=np.vstack([q,q[:18][::-1]*[1,-1]])
 # two right arcs flank a 300 degree left arc
 return np.column_stack((p[:2]+r*(q[:,0:1]*u+q[:,1:]*v),np.full(len(q),p[2])))
def turnaround(a,r):
 s=lengths(a)[-1];p=interp(a,s-r*2.65);u=p-interp(a,s-r*2.65-7)
 b=bulb(p,u,r);return np.vstack([a[lengths(a)<s-r*2.65],b,a[lengths(a)<s-r*2.65][::-1]])
v1=road('KV17327 S3D1',1346)
bridge=road('KV20204 S1D1')
v2=road('KV17327 S6D1')
anchor=road('KV10163 S3D1')[::-1];climb=road('KV15323 S1D1')
camp=loc((10.6422923,59.962491))
cut=np.argmin(np.linalg.norm(anchor[:,:2]-camp,axis=1))
foot=np.argmin(np.linalg.norm(anchor[:,:2]-climb[0,:2],axis=1))
assert np.linalg.norm(anchor[foot]-climb[0])<1
valley=np.vstack([anchor[:cut+1][::-1],v1,bridge,v2])
print('data',len(v1),v1[0],anchor[0],bridge[0],v1[-1],v2[0],bridge[-1],cut,foot,anchor[cut])
link=np.argmin(np.linalg.norm(cl[:460,:2]-anchor[-1,:2],axis=1))
print('junction',link*2,cl[link],anchor[-1])
last=anchor[foot:].copy()
for i,s in enumerate(lengths(last)):last[i,2]+=(cl[link,2]-anchor[-1,2])*max(0,1-(lengths(last)[-1]-s)/120)
entrance=np.vstack([last,cl[link:15:-1]])
# Follow the existing Holmenkollveien downhill, turn in the approach at
# Gressbanen, and take the complete unmodified 2 m ascent back uphill.
start=cl[0];u=cl[0]-cl[4]
near=bulb(start,u,4.8)
full=even(np.vstack([turnaround(valley,8.),anchor[cut:foot+1],turnaround(climb,5.6),entrance,cl[15::-1],near]))
def closest(p,i=0,j=None):return i+np.argmin(np.linalg.norm(full[i:j,:2]-p[:2],axis=1))
n=len(full)-1;sk=closest(valley[-1]);returnCamp=closest(anchor[cut],sk)
base=closest(climb[0],returnCamp);top=closest(climb[-1],base);ret=closest(climb[0],top)
entry=closest(cl[link],ret)
marks=np.array([sk,returnCamp,base,top,ret,n])*2
path=np.vstack([full[:-1],cl])
# Project the turning bulb onto Tryvann's flat apron. Ease the first seam
# under the road crown to avoid a vertical edge at the entrance.
path[n-18:n-14,2]=cl[0,2]+np.array([.487,.345,.198,.063])
path[n-14:n,2]=cl[0,2]
path[n-14:n-11,2]-=np.array([.036,.022,.009])
assert list(marks)==[8848,17694,17898,19202,20506,22836], "Road export changed. Review stations before replacing the game data."
print('marks',marks,'entry',2*entry,'total',(len(path)-1)*2,'ascent',sum(np.maximum(0,np.diff(path[:,2]))))
L=np.linalg.norm(np.diff(path[:,:2],axis=0),axis=1)
print('ds',L.min(),L.max(),'z',np.abs(np.diff(path[:,2])).max(),np.where((L<1.70)|(L>2.30)|(abs(np.diff(path[:,2]))>.5))[0][:10])
assert (L>1.7).all() and (L<2.3).all() and abs(np.diff(path[:,2])).max()<.5


rng=random.Random(324195)
U=rng.uniform
cv2.setNumThreads(3)
dtm=cv2.imread(str(d/'dtm.tiff'),-1)
dom=cv2.imread(str(dl/'dom.tiff'),-1)
assert dtm.shape==(1800,1600) and dom.shape==(1250,1250)
X0,Y0=-1536,-7040
M,N=5760,4608
def ij(x,y):return (round((x-X0)/2),round((y-Y0)/2))
def raster(q):
 a=np.atleast_2d(q)
 return np.rint((a[:,[1,0]]-[Y0,X0])*.5).astype(np.int32)
land=np.zeros((M,N),np.uint8)
mask=np.ones_like(land)
heights=np.zeros((M,N),np.float32)
occupied=np.zeros_like(land)
v=np.gradient(path,axis=0)
yaw=np.arctan2(v[:,1],v[:,0]);right=np.array([-np.sin(yaw),np.cos(yaw)]).T
def side(i,m):return path[i,:2]+m*right[i]
def roadZ(i,m):return path[i,2]-.07+max(0,abs(m)-4)*slopeAt(i,1 if m>0 else -1)
def terrain(x,y):
 e=258468.1189+x*R[0,0]+y*R[1,0];n0=6654033.741+x*R[0,1]+y*R[1,1]
 b=(e-244000)/10-.5;a=(6668000-n0)/10-.5
 i=int(a);j=int(b);a-=i;b-=j
 return float((dtm[i,j]*(1-b)+dtm[i,j+1]*b)*(1-a)+(dtm[i+1,j]*(1-b)+dtm[i+1,j+1]*b)*a)
def slopeAt(i,s):
 return max(-.22,min(.22,(terrain(*side(i,s*14))-path[i,2])/11))
def prop(k,p,angle=0.,a=0.,b=0.,c=0.,label='-'):
 assert len(p)==3
 # Trim shore vegetation to preserve two glimpses of the longnecks.
 if k==2 and -2060<p[1]<-2034 and (1622<p[0]<1651 or 1660<p[0]<1676 or 1710<p[0]<1740):
  a,b=a*.19,b*.47
 row=','.join([str(k)]+[str(round(float(x),3))for x in [*p,angle,a,b,c]]+[str(label).replace(',',' ')[:45]])
 rows.append(row);counts[k]+=1
def maskpoly(pol,code,dest):
 cv2.fillPoly(dest,[raster(pol)],int(code))
def field(p):return land[ij(*p)]
rows=[];counts=collections.Counter()
bld=[];farm=[];flags=[];polys=[]
for t,p in osm:
 if t.get('highway') and t['highway'] in ['service','residential','unclassified','secondary','tertiary','primary','path','cycleway','track','footway']:
  if 10.57<p[0][0]<10.675 and 59.95<p[0][1]<60.023:
   poly=np.array([loc(q)for q in p]);cv2.polylines(occupied,[raster(poly)],False,1,2)
  continue
 code=0
 if t.get('building') and t['building'] not in ('no','roof','construction'):
  if not (10.56<p[0][0]<10.686 and 59.945<p[0][1]<60.025):continue
  poly=np.array([loc(q)for q in p]);bld.append((poly,t))
  maskpoly(poly,1,occupied)
  continue
 if t.get('landuse')=='forest' or t.get('natural')=='wood':code=1
 if t.get('landuse') in ['farmland','meadow','grass','pasture','orchard']:code=2
 if t.get('leisure')=='golf_course':code=8
 if t.get('landuse') in ['residential','retail','commercial','construction','industrial','allotments'] or t.get('amenity')=='parking':code=9
 if t.get('natural')=='water' or t.get('water') or t.get('golf')=='water_hazard':code=7
 if t.get('tourism')=='camp_site':code=10
 if t.get('landuse')=='farmyard':code=2;farm.append((t.get('name',''),np.mean([loc(q)for q in p],axis=0)))
 if t.get('golf') in ['fairway','green','tee','bunker','driving_range']:code={'fairway':3,'green':5,'tee':4,'bunker':6,'driving_range':3}[t['golf']]
 if code:
  poly=np.array([loc(q)for q in p]);polys.append((code,poly))
  if code==5:flags.append(poly.mean(axis=0))
for c0 in [9,1,2,8,10,3,4,5,6,7]:
 for code,p in polys:
  if code==c0:maskpoly(p,code,land)
for i,p in enumerate(path[:entry+61]):
 ix=ij(*p[:2]);mask[ix]=0;heights[ix]=p[2]
dist,lab=cv2.distanceTransformWithLabels(mask,cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
dist*=2.
heights=np.r_[0.,heights[mask==0]][lab]
del mask,lab
def gap(p):return float(dist[ij(*p)])
def level(x,y):
 i,j=ij(x,y);g=dist[i,j];m=terrain(x,y)
 if g>24:return m
 h=heights[i,j]
 blend=np.clip((g-4.)/19,0,1)
 return float(h+(m-h)*blend-.08)
def at(p):
 x,y=p;return (x,y,level(x,y))
def near(p):return np.argmin(np.sum((path[:entry+1,:2]-p)**2,axis=1))
def sceneZ(p):
 if gap(p)<12.:
  i=near(p);m=np.dot(p-path[i,:2],right[i]);return roadZ(i,m)
 return level(*p)
# Preserve the shoreline, pin positions and the opposite shore, even when
# they are more than a kilometre from the sampled road.
def lake(x,y):return 850<x<3200 and -3960<y<-2030 and field((x,y))==7
def ground(x,y):
 g=dist[ij(x,y)]
 if lake(x,y):return 145.05
 if g>28:return terrain(x,y)-.24
 h=heights[ij(x,y)];m=terrain(x,y)
 if g<9.:return float(h-.32-max(0,7.-g)*.11)
 return float(h+min(1.,(g-9.)/17)*(m-h)-.38)
for p in flags:
 if gap(p)<800:prop(22,at(p),U(0,6),0,2.05)
for p,t in bld:
 x,y=p.mean(axis=0)
 g=gap((x,y))
 estate=2090<x<2380 and -2780<y<-2420
 if g>165 and not estate and not (g<390 and 900<x<2700 and y<-2020):continue
 (x,y),(l,w),angle=cv2.minAreaRect(p.astype('float32'))
 if l<w:l,w,angle=w,l,angle+90.
 if min(l,w)<2.1 or l>124 or g<5.75:continue
 tag=t.get('building')
 i=near((x,y))
 farmyard=estate or (i<sk and i>470 and not (6600<2*i<7350))
 typ=7 if tag in ['shed','garage','hut','cabin','garages'] or l*w<45 else 5 if tag in ['barn','stable','farm_auxiliary','cowshed'] or (farmyard and l*w>300 and tag!='farm') else 6 if tag=='apartments' or (base<i<ret and l*w>330) else 4
 if tag=='church':typ=20
 h=[0,0,0,0,U(4.6,6.1),U(5.1,7.9),U(11.,19.),U(2.6,3.3)][min(typ,7)]
 h=float(t.get('building:levels','0'))*2.94 if t.get('building:levels','0').isdigit() and int(t.get('building:levels','0')) else h
 # Keep roof proportions, even on articulated blocks with L-shaped footprints.
 angle=radians(angle);u=np.array([cos(angle),sin(angle)]);v0=np.array([-u[1],u[0]])
 d0=abs(np.dot(right[i],u))*l/2+abs(np.dot(right[i],v0))*w/2
 scale=min(1.,(g-4.95)/max(1.,d0))
 if scale<.37:continue
 palace=estate and tag=='farm' and x<2160
 prop(typ,(x,y,level(x,y)-.25),angle,l*scale,w*scale,8.6 if palace else min(h,27.),'Bogstad' if palace else '-')
for x in range(1122,1480,22):
 for y in range(-1910,-1710,18):
  p=(x+U(-3,3),y+U(-3,3))
  if field(p)==10 and not occupied[ij(*p)] and gap(p)>10.:prop(21,at(p),U(-.4,.1))
# Grove placement follows the real forest outlines. At Bogstad suppress
# unmeasured trees and sample the surface model above ground.
def trees(p,far):
 x,y=p
 if not (0<ij(x,y)[0]<M and 0<ij(x,y)[1]<N):return
 g=gap(p)
 if g<7.1 or (g>470. and not (1100<x<3000 and y<-2000 and g<1320.)):return
 if far and g<44 or not far and g>=44 or occupied[ij(*p)]:return
 f=field(p)
 if f in (3,4,5,6,7,8,10):return
 h=U(9.,19.)
 e,n0=glob(p)
 if 254901<e<257399 and 6654601<n0<6657099:
  k=float(dom[int((6657100-n0)/2),int((e-254900)/2)])-terrain(x,y)
  if k<4.:return
  h=min(26.,k)
 elif U(0.,1.)>{0:.22,1:.98,2:.014,9:.19}.get(f,.17):return
 if not far and g<9 and f!=1 and U(0.,1.)<.7:return
 if 1500<x<2180 and y<-2200 and f!=1 and U(0.,1.)<.87:return
 k=3 if far else 1 if f==1 and U(0,1)<.6 else 2
 prop(k,(x,y,sceneZ(p)-(.58 if not far else 2.5)),U(0,6.),h+(3.2 if far else 0),U(5.1,10.4) if far else h*U(.135,.247),rng.randrange(30000))
for i in range(0,entry,3):
 if sk+26<i<returnCamp-45 or top+22<i<ret-6:continue
 for s in [-1,1]:
  for m in [U(6.3,12),U(13,23),U(23,43)]:
   trees(side(i,s*m),False)
for x in range(16,8360,15):
 for y in range(-5590,-265,15):
  if dist[ij(x,y)]<485 or (1100<x<3000 and y<-2000):trees((x+U(-6,6),y+U(-6,6)),True)
print('pins, buildings, trees',counts)
print('farms',[(s,2*near(p),round(gap(p))) for s,p in farm if s and gap(p)<240 and 0<p[0]<8200][:30])

# Score nearby paddocks using mapped land use and building masks. Keep the animals
# visible from the road, within individual paddocks on either side.
for pos,s,animal,count in [(1590,-1,0,7),(1760,-1,1,5),(2518,1,2,5),(4180,-1,1,4),(4368,1,0,6),(5300,-1,1,6),(6614,1,2,6),(7600,-1,0,5),(8260,1,2,4)]:
 best=(-1,0,0)
 for search in (s,-s):
  for f in range(pos-90,pos+91,6):
   samples=[side(f//2+j,search*m) for j in range(-8,9,2) for m in (8,13,16)]
   score=sum(2*(int(field(a))==2)-int(occupied[ij(*a)])*8-int(field(a)==1)*2 for a in samples)-abs(f-pos)/20+(s==search)*1.
   if score>best[0]:best=(score,f,search)
 if best[0]<0:continue
 i=best[1]//2;s=best[2]
 print('herd',i*2,s,animal)
 for j in range(count):
  station=i-7+2*j
  gap1=s*U(7.35,10.25)
  p=side(station,gap1)
  prop(8,(*p,roadZ(station,gap1)-.07),yaw[station]+rng.choice([0,pi])+U(-.65,.65),animal,rng.random(),rng.random())
 for j in range(i-13,i+15,2):
  a=side(j,s*5.68);b=side(j+2,s*5.68);z=sceneZ(a);dz=sceneZ(b)-z
  prop(14,(*a,z),atan2(*(b-a)[::-1]),np.linalg.norm(b-a),dz,animal==2)
for k in [28,864,1570,2542,4200,6330,6780,7160,8730,17832,18080,18560,19040,20660,21560]:
 for j in range(4 if k%4==0 else 3):
  i=k//2+j;s=1 if j<3 else -1
  m=5.68 if k>17700 else 4.32
  p=side(i,s*m);prop(9,(*p,sceneZ(p)+.035),yaw[i]+s*.81,j+(k%4),U(.91,1.07))
for i in list(range(0,457,18))+list(range(returnCamp+1,top-9,16))+list(range(ret+7,entry-12,19)):
 s=(-1 if i%3==0 else 1)
 p=side(i,s*(5.7 if i>returnCamp else 4.47))
 prop(15,(*p,sceneZ(p)),yaw[i]-s*pi/2)
signs=read('Skiltplate_96-eksport.csv')
markings=read('Vegoppmerking, langsgående_99-eksport.csv')
def getRoad(p):
 g=np.sum((path[:entry+1,:2]-p)**2,axis=1)
 g[sk+23:returnCamp]=1e10
 g[top+16:ret]=1e10
 return int(g.argmin())
# Physical road sections need just one mesh, even on the reverse ride.
sections=[(0,sk+22),(returnCamp-6,top+14),(ret-3,entry+61),(n-14,n+1)]
flags=np.zeros(len(path),int)
for r in markings:
 if not r[22].startswith(('KV17327 S3D1','KV17327 S6D1','KV10163 S3D1','KV15323 S1D1')):continue
 if r[22].startswith('KV17327 S3') and num(r[29])<1347:continue
 if '(' not in r[34]:continue
 pp=np.array([local([float(x)for x in p.split()[:2]])for p in r[34].split('(')[1].split(')')[0].split(',')])
 # Marks on each referenced stretch are matched by their own geometry.
 a,b=sorted([getRoad(pp[0]),getRoad(pp[-1])])
 if b-a>2000:continue
 fl=0
 if r[43]=='Midtlinje':fl=1 if 'Varsel'in r[44] else 2
 if 'Kantlinje'in r[44]:
  q=pp[len(pp)//2];t=getRoad(q)
  fl=16 if 'stiplet'in r[44] else (4 if (q-path[t,:2])@right[t]<0 else 8)
 flags[a:b+1]|=fl
def plate(i,s,k,a=0,label='-',forward=True,height=2.21,offset=0.):
 m=s*(offset or (5.35 if i>=returnCamp else 4.31))
 p=side(i,m)
 prop(k,(*p,sceneZ(p)),yaw[i]+(0 if forward else pi),a,height,999. if i>=n else 0.,label)
used=set()
for r in signs:
 if not r[22].startswith(('KV17327 S3D1','KV17327 S6D1','KV10163 S3D1','KV15323 S1D1','KV13070 S1D1')):continue
 if not r[34].startswith('POINT'):continue
 xy=local([float(x) for x in r[34].split('(')[1].split(')')[0].split()[:2]])
 if r[22].startswith('KV13070'):
  i=n+int(np.argmin(((cl[:,:2]-xy)**2).sum(axis=1)))
 else:i=getRoad(xy)
 if np.linalg.norm(path[i,:2]-xy)>13:continue
 code=r[43].split()[0].split('.')[0];s=1 if (xy-path[i,:2])@right[i]>0 else -1
 if (i,s,code) in used:continue
 used.add((i,s,code))
 med='mot metreringsretning' not in r[46].lower()
 if r[22].startswith('KV10163'):med=not med
 if i>=n and code!='362':continue
 if code=='362' and '.'in r[43].split()[0]:
  speed=int(r[43].split()[0].split('.')[1]);plate(i,s,10,speed,forward=med,offset=4.23 if i>=n else 0.)
 elif code=='512':
  plate(i,s,11)
  if s>0 and i<sk and i%2==0:
   p=side(i+3,s*6.34);prop(17,(*p,sceneZ(p)),yaw[i+3])
 elif code in ('109','202','516','206','208'):
  plate(i,s,12,int(code),forward=med,height=3.04 if code in ('206','208') else 2.22)
  if code=='516':flags[i:i+2]|=512
 elif code=='372':plate(i,s,23,forward=med)
 elif code=='729' and r[44] and len(r[44])<22:plate(i,s,13,label=r[44].upper(),forward=med,height=2.59)
for km,label,s,k in [(12,'BOGSTAD CAMPING',1,13),(165,'SØRKEDALEN',1,24),(394,'OSLO GOLFKLUBB',-1,13),(1110,'BOGSTAD BADEPLASS',-1,13),(1648,'BOGSTAD GÅRD',-1,13),(6616,'STUBBERUD',1,13),(7010,'SØRKEDALEN SKOLE',1,13),(8792,'SKANSEBAKKEN',1,13),(17866,'OLAF BULLS VEI',1,13),(19162,'VOKSEN SKOG',1,13),(21962,'HOLMENKOLLVEIEN',1,13)]:
 plate(km//2,s,k,label=label)
# Real junction mouths; skip any segment already built as the riding road.
junc=set()
for r in roads:
 if r[17]!='K' or r[10]=='Kjørebane':continue
 if r[11].startswith(('KV17327 S6D1','KV15323 S1D1','KV10163 S3D1','KV17327 S3D1','KV13070 S1D1')):continue
 for pp in [pts(r),pts(r)[::-1]]:
  p=local(pp[0][:2])
  if not (250<p[0]<8200 and -5540<p[1]<-478):continue
  if gap(p)>4.4:continue
  i=getRoad(p);u=local(pp[-1][:2])-p
  if np.linalg.norm(u)<4. or i in junc or abs(u@right[i])/np.linalg.norm(u)<.48:continue
  s=1 if u@right[i]>0 else -1
  junc.add(i)
  a=side(i,s*3.04)
  b=a+u/np.linalg.norm(u)*18.
  prop(16,(*a,path[i,2]-.016),atan2(u[1],u[0]),18.,4.8 if r[12]=='K' else 3.8,level(*b)-path[i,2]+.1)
  flags[i-2:i+3]&=~(4 if s<0 else 8)
for i in range(1500,1534,2):
 for s in (-1,1):
  a=side(i,s*3.81);b=side(i+2,s*3.81)
  prop(18,(*a,sceneZ(a)),atan2(*(b-a)[::-1]),np.linalg.norm(b-a),sceneZ(b)-sceneZ(a))
roadrows=[]
for a,b in sections:
 for i in range(a,b):
  h=int(flags[i]);width=3.17 if i<sk else 3.29
  if i>returnCamp and i<entry-10:h|=32
  if field(side(i,-8))==1:h|=64
  if field(side(i,8))==1:h|=128
  if min(abs(i-sk),abs(i-top),abs(i-(n-7)))<20:h=256
  if i<57: h|=32
  # Preserve the turnaround at Gressbanen. Inside verges and the kerb
  # on this 28 m loop would cross the opposite leg and cover the rear wheel.
  if entry+10<i<n-14:h=1|4|8|32
  if min(abs(i-base),abs(i-ret),abs(i-entry),abs(i-returnCamp),abs(i-54),abs(i-(returnCamp-54)))<13: h=256
  roadrows.append(','.join(map(str,[0,int(i==a),i,width,h,round(10.5*slopeAt(i,-1),3),round(10.5*slopeAt(i,1),3)])))
print('marks',np.unique(flags,return_counts=True))
print('props',counts)
# A locally refined mesh keeps terrain heights at the bend while allowing
# broad coverage of both shores and the mountains beyond them.
from functools import lru_cache
@lru_cache(None)
def z(x,y):return round(ground(x,y),2)
def cell(x,y,w):
 cx=x+w//2;cy=y+w//2
 g=dist[ij(cx,cy)]
 golf=900<cx<2550 and -3110<cy<-1770
 if g>1690 and not (800<cx<3600 and -4620<cy<-1800):return
 if w>4 and ((g<28+w*.75) or (golf and w>4) or (g<135+w*.65 and w>16)):
  for a in [0,w//2]:
   for b in [0,w//2]:cell(x+a,y+b,w//2)
  return
 code=int(field((cx,cy)))
 if code==7 and not lake(cx,cy) and g<16:code=0
 vals=[19,x,y,z(x,y),w,z(x+w,y),z(x+w,y+w),z(x,y+w),code]
 rows.append(','.join(map(str,vals)));counts[19]+=1
for x in range(-1024,9472,32):
 for y in range(-6496,608,32):cell(x,y,32)
print(counts,len(rows))
assert len(rows)+len(roadrows)<300000
assert counts[8]==48 and counts[9]==56
np.savetxt(out/'sorkedalen.csv',path,delimiter=',',fmt='%.4f',newline='\n')
(out/'sorkedalen-scene.csv').write_text('\n'.join([','.join(map(str,marks))]+roadrows+rows)+'\n',encoding='utf8')
