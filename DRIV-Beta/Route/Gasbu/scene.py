"""Streamed Hamar landscape for the Windows game. See README.md for inputs."""
from course import *
import struct,gzip,hashlib,random
from PIL import ImageDraw
import buildings,arena
from buildings import Surface, typeface

face=np.dtype([('color','<u4'),('xyz','<f4',(3,3))])
plant=np.dtype([('kind','<i4'),('pose','<f4',(5,))])
def uv(p):
    d=np.gradient(p[:,:2],axis=0)
    d/=np.maximum(1.e-6,np.linalg.norm(d,axis=1))[:,None]
    return np.column_stack([-d[:,1],d[:,0]])
def lateral(a,d,k):
    return a+d*np.broadcast_to(k,(len(a),))[:,None]
def zrow(xy,z):
    return np.column_stack([xy,np.broadcast_to(z,(len(xy),))])
def unit(v):return v/max(1.e-7,np.linalg.norm(v))
class World:
    def __init__(self,c):
        self.c=c;self.road=q=c.road
        self.features=[(i,*v) for i,v in c.ways.items()]
        self.count=(len(q)+62)//64
        self.faces=[bytearray() for _ in range(self.count)]
        self.plants=[bytearray() for _ in range(self.count)]
        self.extra=[]
        self.rng=np.random.default_rng(2246840)
        self.centres=q[32::64,:2]
        assert len(self.centres)==self.count
        self.frame=uv(q)
        # 32 m spatial index with one seed per cell, refined at each lookup.
        keys=np.unique(np.floor(q[::16,:2]/32).astype(int),axis=0)
        self.lo=keys.min(axis=0)-38
        shape=keys.max(axis=0)+39-self.lo
        self.idx=np.zeros(shape,np.int32)
        x,y=np.indices(shape)
        points=(np.stack([x.ravel(),y.ravel()],1)+self.lo+.5)*32
        coarse=q[::20,:2]
        for k in range(0,len(points),600):
            a=points[k:k+600]
            ii=((a[:,None,0]-coarse[:,0])**2+(a[:,None,1]-coarse[:,1])**2).argmin(1)
            self.idx.ravel()[k:k+len(a)]=ii*20
        self.tref=c.height(*q[:,:2].T)
        self.landmap()
    def nearest(self,p):
        k=np.floor(p/32).astype(int)-self.lo
        seed=self.idx[tuple(np.clip(k,0,np.array(self.idx.shape)-1).T)]
        out=np.empty(len(p),np.int32)
        for j in range(0,len(p),4000):
            s=seed[j:j+4000];a=p[j:j+4000];v=np.clip(s[:,None]+np.arange(-48,49,4),0,len(self.road)-1)
            d=self.road[v,:2]-a[:,None,:];best=v[np.arange(len(s)),np.einsum('ijk,ijk->ij',d,d).argmin(1)]
            v=np.clip(best[:,None]+np.arange(-3,4),0,len(self.road)-1)
            d=self.road[v,:2]-a[:,None,:];out[j:j+len(s)]=v[np.arange(len(s)),np.einsum('ijk,ijk->ij',d,d).argmin(1)]
        return out,np.linalg.norm(self.road[out,:2]-p,axis=1)
    def height(self,x,y):
        p=np.column_stack([x,y]);i,r=self.nearest(p);h=self.road[i,2]
        t=self.c.height(*p.T)+(h-self.tref[i])*np.clip(1-(r-18)/245,0,1)
        # Keep a low shoulder beneath the crowned road, flatten the venue.
        t=h+np.clip((r-5)/13,0,1)*(t-h)
        hall=np.clip((np.linalg.norm(p,axis=1)-248)/50,0,1)
        t=128+(t-128)*hall
        return float(t[0]) if np.ndim(x)==0 else t
    def landmap(self):
        # 2 m land cover, hardscape and clearance masks from the same OSM extract.
        size=(5300,7600)
        self.land=Image.new('L',size,0);self.mask=Image.new('L',size,0)
        l=ImageDraw.Draw(self.land);m=ImageDraw.Draw(self.mask)
        for i,t,p,ids in self.features:
            if len(p)<2:continue
            xy=[tuple(v) for v in (p[:,::-1]*.5+[1450,700]).astype(int)]
            tag=t.get('landuse',t.get('natural',''))
            if tag in ('forest','wood'):l.polygon(xy,1)
            if tag in ('farmland','farmyard','meadow','orchard','grassland'):l.polygon(xy,2)
            if tag in ('commercial','residential','retail','industrial'):l.polygon(xy,3)
            if tag=='water' or 'water' in t:l.polygon(xy,4)
            if t.get('amenity')=='parking':l.polygon(xy,5);m.polygon(xy,1)
            if 'building' in t:m.polygon(xy,1);m.line(xy,1,4)
            if 'highway' in t or 'railway' in t:m.line(xy,1,5)
        self.land=np.asarray(self.land);self.mask=np.asarray(self.mask)
    def cover(self,p,mask=False):
        k=np.clip(np.round(p*.5+[700,1450]).astype(int),0,[7599,5299])
        return (self.mask if mask else self.land)[k[:,0],k[:,1]]
    def distribute(self,buf,p,isplant=False):
        # Render an object from each approach. Never duplicate overlapping
        # return geometry inside the 7-slot streaming window.
        buckets=self.plants if isplant else self.faces
        for j in range(0,len(p),2300):
            a=p[j:j+2300];b=self.centres
            dis=(a[:,None,0]-b[:,0])**2+(a[:,None,1]-b[:,1])**2
            for _ in range(4):
                idx=dis.argmin(axis=1);r=np.arange(len(idx))
                keep=dis[r,idx]<(270 if isplant else 670)**2
                if not keep.any():break
                ii=idx[keep];order=ii.argsort(kind='stable');ii=ii[order]
                pack=buf[j+r[keep][order]]
                ends=np.r_[0,np.where(np.diff(ii))[0]+1,len(ii)]
                for u,v in zip(ends,ends[1:]):buckets[ii[u]].extend(pack[u:v].tobytes())
                # If a hairpin or switchback revisits the same surface after
                # 3-6 tiles, the second copy belongs exactly 7 tiles later.
                # Thus the first rolls out on the very frame it rolls in.
                if _==0 and not isplant:
                    for direction in (-1,1):
                        offset=np.arange(3 if direction==1 else 5,7)*direction
                        adj=(idx[:,None]+offset)%self.count
                        revisited=np.min(dis[r[:,None],adj],axis=1)<90**2
                        ix=(idx[revisited]+7*direction)%self.count
                        dis[r[revisited],ix]=0.
                dis[r[:,None],(idx[:,None]+np.arange(-6,7))%self.count]=1e14
                if not isplant and _==0:
                    dis[dis>300**2]=1e14
    def tris(self,xyz,col,at=None):
        if not len(xyz):return
        buf=np.empty(len(xyz),face)
        buf['color']=col;buf['xyz']=xyz
        self.distribute(buf,buf['xyz'][:,:,:2].mean(1) if at is None else at)
    def quads(self,a,b,c,d,col):
        pts=np.stack([a,b,c,d],axis=1)
        self.tris(pts[:,[0,1,2]],col)
        self.tris(pts[:,[0,2,3]],col)
    def tri(self,a,b,c,rgb):
        self.extra.append((rgb,(a,b,c)))
    def flush(self,label):
        print(label,len(self.extra),flush=True)
        if self.extra:
            buf=np.array(self.extra,face)
            self.distribute(buf,buf['xyz'][:,:,:2].mean(1))
            self.extra.clear()
    def terrain(self):
        print('terrain',flush=True)
        # Continuous, shared lattice under both directions. The near swath
        # uses 8 m sampling; a recessed 24 m skirt seals distant sightlines.
        for step,inner,outer in [(24,190,655),(8,0,240)]:
            x,y=np.mgrid[-792:12600:step,-2376:6800:step]
            p=np.column_stack([x.ravel(),y.ravel()]);k=np.clip(np.floor(p/32).astype(int)-self.lo,0,np.array(self.idx.shape)-1)
            seed=self.idx[tuple(k.T)]
            r=np.linalg.norm(p-self.road[seed,:2],axis=1)
            p=p[(r>=inner)&(r<=outer)]
            verts,ids=np.unique(np.vstack([p,p+[step,0],p+[step,step],p+[0,step]]),axis=0,return_inverse=True)
            z=self.height(*verts.T)
            idx,rr=self.nearest(verts)
            z-=np.where(rr<14,.64,.15) if step==8 else 3.2
            z[np.linalg.norm(verts,axis=1)<242]=127.80 if step==8 else 123.
            cover=self.cover(p+step/2)
            col=np.array([0x799449,0x607d4e,0x839653,0x779254,0x426b78,0x65656a])[cover]
            # Mjøsa and the wetlands at Åkersvika.
            z[self.cover(verts)==4]=np.minimum(z[self.cover(verts)==4],122.7)
            v=zrow(verts,z)[ids.reshape(4,-1)]
            self.quads(*v,col)
    def keep_clear(self,xy,margin):
        # The height lookup may choose either leg at a fork. Check actual
        # horizontal separation from all legs before planting or lighting.
        clear=np.ones(len(xy),bool)
        for j in range(0,len(self.road),64):
            segment=self.road[j:j+64,:2]
            near=np.flatnonzero(clear & ((xy>=segment.min(0)-margin)&(xy<=segment.max(0)+margin)).all(1))
            if len(near):
                diff=xy[near,None,:]-segment[None,:,:]
                clear[near]=np.min(np.einsum('ijk,ijk->ij',diff,diff),axis=1)>margin**2+1
        return clear
    def vegetation(self):
        # Firs along forest edge, deciduous garden trees, field-edge hedges,
        # separate low flowers and grass tufts at the verge.
        rng=self.rng
        for group,n in enumerate((54000,22000,19000)):
            ii=rng.integers(0,len(self.road),n)
            p=self.road[ii,:2]+self.frame[ii]*rng.choice([-1.,1.],(n,1))*rng.uniform(*[(7,95),(4.6,12),(66,235)][group],size=(n,1))
            cover=self.cover(p);idx,rr=self.nearest(p)
            good=(self.cover(p,True)==0)&(cover!=4)&(cover!=5)&(np.linalg.norm(p,axis=1)>310)&(rr>(4.35 if group==1 else 6.4))
            keep=np.array([[.091,.53,.012,.065,0,0],[.85,.75,.77,.24,0,0],[.11,.77,.04,.036,0,0]])[group,cover]
            good&=rng.random(n)<keep
            p=p[good];cover=cover[good];rr=rr[good]
            kinds=(np.where((cover==1)&(rng.random(len(p))<.85),rng.integers(0,6,len(p)),rng.integers(6,13,len(p))) if group==0 else
                   rng.choice([13,14,15,16,17,18,19,20,21,22,23],len(p)) if group==1 else rng.integers(24,26,len(p)))
            z=self.height(*p.T)-np.where(rr<13,.36,.17)
            pr=np.empty(len(p),plant);pr['kind']=kinds
            pr['pose']=np.column_stack([p,z,rng.uniform(.68,1.36,len(p)),rng.random(len(p))*6.28])
            safe=self.keep_clear(p,5.96 if group==1 else 7.35)
            self.distribute(pr[safe],p[safe],True)
            print('vegetation',group,len(pr),flush=True)
        # Break up the lawns on either side of the arena. Keep both doors,
        # car parks and sight lines into the hotel courtyard open.
        p=np.array([(x,y) for x in range(-252,315,13) for y in range(-256,276,13)],dtype=float)
        p+=rng.uniform(-3,3,p.shape)
        far=(p[:,1]>.437*p[:,0]+124)|(p[:,0]<-177)|(p[:,1]<-195)
        take=far & (np.linalg.norm(p,axis=1)<308) & (self.cover(p,True)==0) & (self.cover(p)<4) & self.keep_clear(p,8.)
        p=p[take & (rng.random(len(p))<.51)]
        pr=np.empty(len(p),plant)
        pr['kind']=rng.integers(5,13,len(p))
        pr['pose']=np.column_stack([p,self.height(*p.T)-.31,rng.uniform(.8,1.3,len(p)),rng.random(len(p))*6.28])
        self.distribute(pr,p,True)
    def save(self):
        sizes=np.array([(len(a)//40,len(b)//24) for a,b in zip(self.faces,self.plants)])
        print('geometry',sizes.sum(0),'max',sizes.max(0),sizes.argmax(0),flush=True)
        assert sizes[:,0].max()<=65000 and sizes[:,1].max()<=900
        with (self.c.root/'hamar-gasbu.bin').open('wb') as f:
            f.write(struct.pack('<4si',b'HAM2',self.count))
            for i,(a,b) in enumerate(sizes):
                f.write(struct.pack('<ii',a,b));f.write(self.faces[i]);f.write(self.plants[i])
        (self.c.root/'gasbu-arena.bin').write_bytes(arena.build())

    def carriageway(self):
        q=self.road;side=self.frame
        m=self.c.marks
        s=np.arange(len(q))*2
        # Both passes use the same asphalt and crown on Gåsbuvegen.
        i,d=buildings.nearest(q[:m['turn']//2-50],q[m['turn']//2:,:2])
        hidden=np.r_[np.zeros(m['turn']//2,dtype=bool),d<1.73]
        # Fill the transition where the two tracks separate at a junction.
        hidden=hidden & np.roll(hidden,1) & np.roll(hidden,-1)
        outside=(s>116)&(s<s[-1]-116)
        wide=(s>554)&(s<s[-1]-434)
        junction=np.zeros(len(q),bool)
        for name in sorted(self.c.used):
            t,p,ids=self.c.ways[name]
            if t.get('junction')=='roundabout':
                centre=(p.min(0)+p.max(0))*.5
                if np.ptp(p,axis=0).max()<6:continue
                junction|=np.linalg.norm(q[:,:2]-centre,axis=1)<28
        island=(abs(s-m['repeat'])<68)|(abs(s-m['decision'])<68)
        hairpin=(abs(s-m['turn'])<65)
        junction|=island|hairpin
        width=np.where(wide,3.65,np.where(outside,2.42,3.35))
        width=np.where(junction,4.08,width)
        width=filt(width,2)
        def band(left,right,h,col,show):
            def edge(u):
                return zrow(lateral(q[:,:2],side,u),q[:,2]+h-.028*(np.minimum(abs(u),3.65)/3.35)**2)
            a=edge(left);b=edge(right)
            k=np.flatnonzero((show&~hidden)[:-1])
            self.quads(a[k],a[k+1],b[k+1],b[k],col)
        band(-width,0,0,0x47484c,outside)
        band(0,width,0,0x47484c,outside)
        band(-width,width,.001,0x204e7b,~outside)
        band(-.063,.063,.020,0xf6c746,wide&~junction&(s%12<6))
        for sign in (-1,1):
            band(sign*(width-.31),sign*(width-.19),.020,0xf0ead6,outside&~junction)
            band(sign*2.98,sign*3.06,.02,0xf0ead6,~outside)
            # Local aggregate and a shallow sloping shoulder that seals the terrain.
            band(width*sign,(width+.39)*sign,-.014,0xa49a87,outside&~junction)
            start=lateral(q[:,:2],side,(width+.35)*sign)
            finish=lateral(q[:,:2],side,(width+2.8)*sign)
            a=zrow(start,q[:,2]-.056);b=zrow(finish,np.minimum(q[:,2]-.42,self.height(*finish.T)-.22))
            k=np.flatnonzero((wide&~hidden&~junction)[:-1])
            self.quads(a[k],a[k+1],b[k+1],b[k],0x788d4e)
        # Kerbs and railway/river bridge railings. Street lamps outside the venue.
        bridges=np.zeros(len(q),bool)
        for way in sorted(self.c.used):
            t,p,ids=self.c.ways[way]
            if 'bridge' in t:
                k=buildings.nearest(q,p[[0,-1]])[0];a,b=sorted(k)
                if b-a<110:bridges[max(a-4,0):b+4]=True
        for sign in (-1,1):
            k=np.flatnonzero((bridges&~hidden)[:-1])
            base=lateral(q[:,:2],side,sign*(width+.24))
            for h,thick in [(.12,.17),(.66,.21),(1.07,.1)]:
                a=zrow(base,q[:,2]+h);b=zrow(base,q[:,2]+h+thick)
                self.quads(a[k],a[k+1],b[k+1],b[k],0x9daba9)
            for j in k[::2]:
                f=Surface(self.tri,base[j],-sign*side[j]);f.box(0,q[j,2]+.5,.115,1.4,0,.1,0x596974)
        for j in range(300,len(q)-260,18):
            if hidden[j] or junction[j] or not (s[j]<4090 or s[j]>m['end']-4960 or 5600<s[j]<6440):continue
            point=q[j,:2]+side[j]*5.1
            if np.min(np.sum((q[:,:2]-point)**2,axis=1))<4.74**2:continue
            z=q[j,2];f=Surface(self.tri,point,-side[j])
            f.box(0,z+2.8,.108,8.3,0,.105,0x828e94)
            f.box(0,z+6.91,.083,.075,1.58,1.62,0x7b8890)
            f.box(0,z+6.86,.33,.104,1.94,.88,0x364550)
            f.box(0,z+6.80,.25,.03,1.90,.76,0xf3eaca)
        self.flush('bridge and lighting')
    def rotaries(self):
        # Kerbed, planted centre with a granite apron on Korslundkrysset.
        t,p,ids=self.c.ways['W208076829']
        centre=(p.max(0)+p.min(0))*.5
        z=self.road[self.c.marks['foot']//2,2]
        angles=np.linspace(0,2*np.pi,65);circle=np.column_stack([np.cos(angles),np.sin(angles)])
        for r1,r2,h1,h2,col in [(0.01,6,.57,.54,0x779254),(6,8.7,.54,.17,0x799449),
                (8.7,8.79,.17,.04,0xc3b8ab),(8.79,9.88,.04,.022,0x898886),
                (9.88,10.04,.022,.024,0xf0ead6),(10.04,18.7,-.064,-.073,0x44454a)]:
            a=zrow(centre+circle*r1,z+h1);b=zrow(centre+circle*r2,z+h2)
            self.quads(a[:-1],b[:-1],b[1:],a[1:],col)
        p=centre+circle[:-1:4]*5.4
        pr=np.empty(len(p),plant);pr['kind']=np.arange(len(p))%3+13
        pr['pose']=np.column_stack([p,np.full(len(p),z+.5),np.full(len(p),.84),angles[:-1:4]])
        self.distribute(pr,p,True)
        for a in circle[::16][:4]:
            f=Surface(self.tri,centre+a*8.6,a)
            f.box(0,z+1.1,.083,2.1,0,.08,0x8a9399)
            f.box(0,z+1.9,1.14,.48,.13,.11,0x15272c)
            for i in (-.32,.05,.42):
                for h in (-1,1):
                    A,B,C,D=[f.point(i+x,z+1.9+y*h,.15) for x,y in [(-.2,0),(-.05,0),(.09,.195),(-.06,.195)]]
                    self.tri(A,B,C,0xffd12c);self.tri(A,C,D,0xffd12c)
        self.flush('Korslund')
    def streets(self):
        # Retain even minor turnoffs and driveways. Junction taps are brought
        # up to just underneath the racing surface where they join it.
        pieces=[]
        for i,t,p,ids in self.features:
            h=t.get('highway','')
            if i in self.c.used or len(p)<2 or h not in ('trunk','trunk_link','primary','secondary','tertiary','unclassified','residential','service','living_street','cycleway','footway','track'):continue
            if 'tunnel' in t or (t.get('area')=='yes') or i=='W118809443':continue
            if h in ('footway','track') and np.linalg.norm(p.mean(0))>320:continue
            width={'trunk':4,'primary':3.4,'secondary':3.3,'tertiary':3,'service':1.95,'footway':1.1,'cycleway':1.4,'track':1.65}.get(h,2.7)
            pieces.append((p,width,0x898886 if h in ('cycleway','footway') else 0x55565a if h in ('track','service') else 0x434549))
        centers=np.array([p.mean(0) for p,w,col in pieces])
        _,rr=buildings.nearest(self.road,centers)
        with_roads=[]
        for j,(p,w,col) in enumerate(pieces):
            if rr[j]>160+np.ptp(p,axis=0).max()*.67:continue
            if dist(p)[-1]<1:continue
            xy=interp(p,np.linspace(0,dist(p)[-1],max(3,int(dist(p)[-1]/4)+1)))
            v=uv(xy)
            with_roads.append(np.column_stack([xy,v*w,np.full(len(v),col),np.arange(len(v))]))
        a=np.vstack(with_roads);xy=a[:,:2]
        idx,r=self.nearest(xy)
        z=self.height(*xy.T)-.12
        z=np.minimum(z,self.road[idx,2]-np.clip((6-r)*.088,0,.38))
        good=(r<150)&(np.linalg.norm(xy,axis=1)>116)
        k=np.flatnonzero(good[:-1]&(a[1:,5]>0))
        l=zrow(xy+a[:,2:4],z);r=zrow(xy-a[:,2:4],z)
        self.quads(l[k],l[k+1],r[k+1],r[k],a[k,4].astype(int))
    def venue(self):
        # The fire station faces the access road just after the Viking Ship.
        # Other mapped buildings outside the hotel parcel share the city generator.
        import motel,signs
        print('motel',motel.build(self.features,self.road,self.height,self.tri))
        self.flush('motel')
        signs.build(self.features,self.road,self.height,self.tri)
        self.flush('signage')
        t,p,ids=self.c.ways['W109938580']
        p=p[:-1]
        body,faces,area=buildings.footprint(p,.08)
        lens,norm=buildings.shell(self.tri,body,faces,126,135.6,.25,0x924e3d,0x384651,0xdededc)
        for j,width in enumerate(lens):
            if width<19:continue
            f=Surface(self.tri,(body[j]+body[(j+1)%len(body)])*.5,norm[j])
            f.box(0,134.7,width,1.05,.16,.17,0x5c3532)
            f.text(typeface(),'HAMAR BRANNSTASJON',0,134.73,18,.76,.19,0xfffbef)
            for u in np.arange(3.,width-2,5.7)-width/2:
                f.panel(u,130.4,4.42,4.9,.04,0x374455)
                f.panel(u,130.3,4.15,4.57,.06,0xc34535)
                for h in range(4):f.panel(u,128.84+h*1.02,3.96,.71,.08,0x465b68)
                f.panel(u,133.47,4.,.72,.04,0x34505b)
        self.flush('fire station')
        # Perpendicular parking next to the two mapped arena aisles and
        # parallel to the edge of the Gåsbu car park.
        cars=[np.fromfile(HERE.parents[1]/'Content/DrivData'/('hamar-extra%d.bin'%k),face) for k in (2,3)]
        for origin,direction,count,lot in [((-88,-140),(.91,.41),29,'W117891792'),((-4,-102),(.912,.410),18,'W117891792'),
               ((11849,5912),(.99,-.14),15,'W80900132')]:
            axis=unit(np.array(direction))
            normal=np.array([-axis[1],axis[0]])
            for j in range(count):
                pos=origin+axis*2.83*j
                if not all(buildings.inside(pos+normal*u,self.c.ways[lot][1]) for u in (-2.5,2.5)):continue
                if np.min(np.linalg.norm(self.road[:,:2]-pos,axis=1))<8:continue
                h=self.height(*pos)-.078
                if lot=='W80900132':h=533.75
                for shift in (-1.365,1.365):
                    a,b,c,d=[(*tuple(pos+normal*x+axis*(shift+y)),h+.032) for x,y in ((-2.63,0),(2.63,0),(2.63,.065),(-2.63,.065))]
                    self.tri(a,b,c,0xf0ead6);self.tri(a,c,d,0xf0ead6)
                if j%5 not in (1,3):continue
                car=cars[(j//2)%2].copy()
                car['xyz'][:,:,:2]=car['xyz'][:,:,:2]@np.array([normal,-axis])*(1 if j%3 else -1)+pos
                car['xyz'][:,:,2]+=h
                self.distribute(car,car['xyz'][:,:,:2].mean(1))
        self.flush('car parks')
        for i,t,p,ids in self.features:
            if len(p)<4 or t.get('amenity')!='parking' or i=='W690696774':continue
            if np.linalg.norm(p.mean(0))>240 and np.linalg.norm(p.mean(0)-self.road[self.c.marks['turn']//2,:2])>240:continue
            poly=buildings.footprint(p,.21)
            if not poly:continue
            body,faces,area=poly
            verts=zrow(body,self.height(*body.T)-.11)
            if i=='W80900132':verts[:,2]=533.68
            self.tris(verts[list(faces)],0x65656a)
        buildings.build(self.features,self.road,self.height,self.tri)
        self.flush('street fronts')
def run(c):
    c.ride();w=World(c)
    w.carriageway();w.rotaries();w.streets();w.terrain();w.vegetation();w.venue();w.save()
if __name__=='__main__':
    run(Course(sys.argv[1]))
