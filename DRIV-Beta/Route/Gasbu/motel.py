"""Vikingskipet Hotell & Spiseri court for DRIV.

Footprints and walkways are from OpenStreetMap contributors (ODbL).
Windows, terraces, colours, parking bays and movable objects are models.
"""
import math
import numpy as np
from buildings import Surface, typeface, footprint, shell

ORIGIN = np.array([192.7,-118.9])
A = np.array([.55,-.835])
A /= np.linalg.norm(A)
ROT = np.array([A,[-A[1],A[0]]])
WOOD, LIGHT, INK = 0xb48a60,0xf7f4de,0x26313c
GLASS, GRAY, ORANGE = 0x426279,0x99a5a6,0xf49647
CLAD = 0x505655
BASE = 127.975


def build(features,road,ground,tri):
    """Emit into the parent's distance-indexed HAM2 tiles."""
    ways = {i:q for i,t,q,ids in features if i in {
        'W303953978','W303953979','W303953980','W303953981',
        'W303953982','W303953985','W690696776','W690696774',
        'W690696768','W690696769','W690696771','W690696773'}}
    letters=typeface()

    def world(p):
        x,y,z=p
        return (ORIGIN[0]+x*A[0]-y*A[1],ORIGIN[1]+x*A[1]+y*A[0],BASE+z)

    def face(a,b,c,col):
        tri(world(a),world(b),world(c),int(col))

    def quad(a,b,c,d,col):
        face(a,b,c,col)
        face(a,c,d,col)

    def box(x,y,z,w,d,h,col):
        lo,hi=z-h/2,z+h/2
        ring=[(x+w*s/2,y+d*t/2) for s,t in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        for a,b in zip(ring,ring[1:]+ring[:1]):
            quad((*a,lo),(*b,lo),(*b,hi),(*a,hi),col)
        quad(*[(*p,hi) for p in ring],col)

    def stripe(a,b,w,z,col):
        x,y=b[0]-a[0],b[1]-a[1]
        t=w*.5/math.hypot(x,y)
        u,v=-y*t,x*t
        quad((a[0]-u,a[1]-v,z),(b[0]-u,b[1]-v,z),
             (b[0]+u,b[1]+v,z),(a[0]+u,a[1]+v,z),col)

    def planter(x,y,span=2.1):
        box(x,y,.21,span,.72,.55,0x9e9281)
        box(x,y,.51,span+.04,.8,.12,0xc8bdb0)
        box(x,y,.56,span-.09,.62,.09,0x573c27)
        for j in range(6):
            u=x+span*(j-2.5)/6.5
            v=y+.07*math.cos(j*2)
            h=.72+.05*math.sin(j*3.8)
            box(u,v,h-.03,.33,.46,.32,0x48652c if j%2 else 0x708d39)
            for k in (-1,1):
                box(u+k*.034,v+k*.125,h+.16,.133,.178,.116,
                    [0xf65045,0xffd34c,0xff899a,0xffe8a5][(j+k)%4])

    def picnic(x,y):
        box(x,y,.86,1.96,.79,.08,WOOD)
        for s in (-1,1):
            box(x,y+s*.63,.47,2.,.27,.095,WOOD)
            box(x+s*.62,y,.36,.15,.54,.94,0x996c42)
            box(x+s*.62,y,.37,.14,1.41,.13,0x986538)

    # Use the irregular mapped parking outline, including the small cutout
    # by the entrance. The tarmac is below the playable strip.
    q,ff,_=footprint((ways['W690696774']-ORIGIN)@ROT.T,.03)
    for i,j,k in ff:
        face((*q[i],0.),(*q[j],0.),(*q[k],0.),0x55565a)
    for a,b in zip(q,np.roll(q,-1,axis=0)):
        if min(a[0],b[0])>-28 and (a[1]<-6 or min(a[1],b[1])>7.5):
            stripe(a,b,.18,.016,0xb0ada3)
    for n in (768,769,771,773):
        path=(ways['W690696'+str(n)]-ORIGIN)@ROT.T
        for a,b in zip(path[:-1],path[1:]):
            stripe(a,b,1.48,-.024,0xbeb6a4)

    # Two-tier timber galleries, paired stair landings and slim steel
    # balustrades. All façade distances are measured along each mapped wall.
    def gallery(w,l,levels,balcony):
        bays=max(1,round(l/3.9))
        span=l/bays
        for k in range(bays):
            a=(k+.5)*span-l/2
            for level in range(levels):
                z=level*3.01
                g=a-span*.17
                w.panel(g,z+1.31,span*.45,1.68,.06,LIGHT)
                w.panel(g,z+1.31,span*.4,1.55,.085,GLASS)
                w.panel(g,z+1.62,span*.395,.85,.096,
                        (0x6e97ab,0x90aab8,0x9b9889)[(k+level)%3])
                w.panel(g,z+1.31,.054,1.58,.117,LIGHT)
                w.panel(g,z+1.64,span*.42,.051,.119,LIGHT)
                w.box(g,z+.466,span*.5,.084,.168,.165,GRAY)
                u=a+span*.27
                w.panel(u,z+1.2,1.07,2.28,.038,0xdae0dc)
                w.panel(u,z+1.18,.955,2.17,.06,0x766756)
                w.panel(u,z+1.67,.69,.83,.085,GLASS)
                w.panel(u-.31,z+1.03,.14,.052,.098,LIGHT)
                w.panel(u-.65,z+1.87,.153,.22,.065,0xffe6b3)
            if balcony:
                # square pillars and rail divisions
                u=a-span/2+.07
                w.box(u,2.93,.115,6.2,1.62,.12,WOOD)
                w.box(u,2.93,.176,.27,1.64,.2,GRAY)
                for r in range(11):
                    w.panel(u+span*(r+.5)/11,3.65,.026,1.07,1.57,GRAY)
        if balcony:
            w.box(0,3.01,l,.23,1.56,1.58,0xc99e6c)
            w.box(0,4.2,l,.064,1.62,.15,GRAY)
            w.box(0,3.29,l,.047,1.59,.1,GRAY)
            w.box(0,6.09,l+.28,.17,1.84,1.88,0x9d764e)
            w.box(l/2-.063,2.92,.12,6.18,1.62,.12,WOOD)
            # Balcony soffits are visible from a cyclist's low eye line.
            for z in (2.88,5.99):
                quad(w.point(-l/2,z,.01),w.point(l/2,z,.01),
                     w.point(l/2,z,1.55),w.point(-l/2,z,1.55),0xb48c62)

    for number in (303953978,303953979,303953980,303953981,303953982,
                   303953985,690696776):
        key='W'+str(number)
        q,ff,_=footprint((ways[key]-ORIGIN)@ROT.T,.12)
        hotel=number in (303953978,303953979,303953980)
        main=number==303953980
        lengths,normals=shell(face,q,ff,-1,6.13 if hotel else 3.2,
                              1.89 if hotel else 1.2,
                              CLAD if hotel else 0x895b44,0x4c5155,True)
        for i,(l,n) in enumerate(zip(lengths,normals)):
            if l<2.5:
                continue
            a=(q[i]+q[(i+1)%len(q)])/2
            wall=Surface(face,a,n)
            if not hotel:
                if l>4.6:
                    wall.panel(0,1.65,1.54,1.36,.06,LIGHT)
                    wall.panel(0,1.65,1.4,1.19,.09,GLASS)
                    wall.panel(0,1.65,.06,1.21,.1,LIGHT)
                continue
            front=n[1]<-.75 if main else n[1]>.75
            cladding=0x696c67 if front else 0x62635e
            for u in np.arange(.21,l,.42 if front else .95):
                wall.panel(u-l/2,3.02,.042,6.05,.022,cladding)
            wall.panel(0,.13,l,.31,.033,0x868784)
            if l>9 and abs(n[1])>.8:
                gallery(wall,l,2,front)
            elif l>7:
                # Tall vertical glazing where the stairwell faces the lawn.
                for u in (-1.35,1.35):
                    wall.panel(u,3.15,1.1,5.89,.076,GRAY)
                    wall.panel(u,3.15,.97,5.68,.086,GLASS)
                    for h in (1.02,2.8,4.6):
                        wall.panel(u,h,1.,.054,.095,LIGHT)
            elif front and l>2.78:
                gallery(wall,l,2,False)
        if hotel:
            middle=q.mean(axis=0)
            box(*middle,7.9,.74,.63,2.31,0x75706b)
            box(*middle,9.08,.9,.81,.13,INK)
        if hotel and not main:
            a,b=q[:,0].min(),q[:,0].max()
            y=q[:,1].max()-.82
            # Exposed stairways on each projecting gallery end.
            for sign in (-1,1):
                x=(a+4.98 if sign==-1 else b-4.98)
                for j in range(16):
                    box(x-sign*.264*(j+.5),y,3.02-.183*j,.277,1.31,.123,WOOD)
                    if not j%3:
                        box(x-sign*.264*(j+.5),y+.64,3.57-.183*j,.067,.07,1.13,GRAY)
                for h in (0.,1.12):
                    quad((x,y+.64,3.04+h),(x-sign*4.24,y+.64,.104+h),
                         (x-sign*4.24,y+.64,.203+h),(x,y+.64,3.14+h),GRAY)


    # Reception fascia, timber awning, double glazed doors, and hotel pylon.
    door=Surface(face,(-5.94,13.44),(.167,-.986))
    door.box(0,1.39,4.24,2.96,.49,.91,0x292e32)
    for u in (-.72,.72):
        door.panel(u,1.29,1.41,2.58,.51,GRAY)
        door.panel(u,1.32,1.28,2.37,.537,GLASS)
        door.panel(u*.25,1.09,.07,.69,.557,LIGHT)
    door.box(0,3.,5.27,.28,2.9,3.17,WOOD)
    door.box(0,3.44,5.26,.84,2.95,.17,INK)
    door.text(letters,'RESEPSJON',0,3.44,4.67,.57,2.979,LIGHT)
    for u in (-2.41,2.41):
        door.box(u,1.44,.158,3.11,2.61,.155,WOOD)
    for x,y,n in ((-24.44,9.50,-1),(27.59,.11,-1)):
        box(x,y,1.94,.23,1.84,4.02,INK)
        box(x,y,.2,.54,2.12,.49,GRAY)
        pole=Surface(face,(x,y),(n,0))
        pole.panel(0,3.26,1.56,.06,.135,ORANGE)
        pole.text(letters,'VIKINGSKIPET',0,2.99,1.69,.29,.15,LIGHT)
        pole.text(letters,'HOTELL',0,2.64,1.29,.36,.151,ORANGE)
        pole.text(letters,'& SPISERI',0,2.34,1.41,.27,.151,ORANGE)
        pole.panel(0,1.4,.82,.82,.146,0x125dba)
        pole.text(letters,'P',0,1.4,.53,.68,.155,LIGHT)
        for s in (-1,1):
            quad((x-.135,y+.39*s,3.84),(x-.135,y+.22*s,3.84),
                 (x-.135,y,3.48),(x-.135,y+.09*s,3.4),ORANGE)

    # Picnic lawn, house lights, tulip boxes and a Posten drop box.
    for x,y in [(-11.5,-9.45),(17.85,-9.18),(-18,9.75),(.1,10.4),(25.,9.67)]:
        picnic(x,y)
    for x,y in [(-23.1,-9.38),(-6.1,-9.52),(8.3,-9.24),(27.6,-4.95),
                (-22.3,9.16),(-10.96,10.26),(-1.18,10.5),(11.25,10.62)]:
        planter(x,y)
    for x,y in [(-25,-8.22),(27.58,4.38),(3.17,-8.72),(-14.8,9.97)]:
        box(x,y,2.38,.138,.138,5.1,GRAY)
        box(x,y,4.99,.79,.39,.137,INK)
        box(x,y,4.887,.69,.28,.09,LIGHT)
    box(-6.19,11.34,.85,.57,.44,1.77,0xc6202a)
    box(-6.19,11.12,1.47,.45,.04,.093,INK)

    def vehicle(x,y,paint,flip=False):
        # Rounded bonnet and boot, separate glazed greenhouse with B-pillars,
        # recessed axles, tyres and hubs. All vehicle coordinates are local.
        s=-1 if flip else 1
        def v(u,w,z):
            return (x+s*u,y+s*w,z)
        def body(a,b,colour):
            for j,(p,q) in enumerate(zip(a,a[1:]+a[:1])):
                quad(p,q,b[(j+1)%4],b[j],colour)
        def ring(rear,nose,width,z):
            return [v(rear,-width,z),v(nose,-width,z),v(nose,width,z),v(rear,width,z)]
        base=ring(-2.01,2.02,.791,.17)
        belt=ring(-2.14,2.18,.891,.67)
        bonnet=ring(-2.1,2.05,.847,.86)
        cabin=ring(-1.87,1.17,.835,.857)
        roof=ring(-1.43,.58,.683,1.47)
        body(base,belt,0x303742)
        body(belt,bonnet,paint)
        quad(*bonnet,paint)
        body(cabin,roof,0x2c4657)
        quad(*roof,paint)
        for side in (-1,1):
            def sidebox(u,w,z,a,b,h,c):
                box(*v(u,side*w,z),a,b,h,c)
            sidebox(1.95,.66,.775,.39,.29,.143,0xfffee1)
            sidebox(-2.088,.66,.775,.14,.385,.215,0xd3263e)
            sidebox(.74,.908,1.04,.21,.17,.11,paint)
            sidebox(.15,.886,.796,.19,.05,.052,GRAY)
            sidebox(-1.29,.886,.796,.19,.05,.052,GRAY)
            for lo,hi in [(-1.78,-1.39),(-.34,-.34),(1.10,.58)]:
                quad(v(lo-.056,side*.857,.863),v(lo+.056,side*.857,.863),
                     v(hi+.056,side*.693,1.485),v(hi-.056,side*.693,1.485),INK)
            for axle in (-1.39,1.4):
                def wheel(k,r,d):
                    t=k*math.pi/5
                    return v(axle+math.cos(t)*r,side*d,.326+math.sin(t)*r)
                for i in range(10):
                    quad(wheel(i,.327,.727),wheel(i+1,.327,.727),
                         wheel(i+1,.327,.914),wheel(i,.327,.914),0x20232c)
                    quad(wheel(i,.327,.914),wheel(i+1,.327,.914),
                         wheel(i+1,.199,.914),wheel(i,.199,.914),0x101826)
                    face(wheel(i,.199,.914),wheel(i+1,.199,.914),
                         v(axle,side*.94,.326),0xc3c9cc if i%2 else 0x77818c)
        box(x+s*2.14,y,.633,.087,.78,.243,INK)
        box(x+s*2.194,y,.617,.035,.502,.121,LIGHT)
        box(x-s*2.145,y,.626,.05,.502,.121,LIGHT)

    # Guest bicycles racked between reception and the east wing.
    box(5.8,10.93,.28,4.49,.075,.085,INK)
    for j,paint in enumerate((0xe43435,0x244c9e,0xecba33)):
        x,y=4.7+.98*j,10.01
        box(x+.18,10.93,.36,.062,.084,.98,GRAY)
        def edge(a,b,diameter,color):
            u,v=b[0]-a[0],b[1]-a[1]
            h=.5*diameter/math.hypot(u,v)
            l,r=-v*h,u*h
            a0=(x,y+a[0]-l,a[1]-r)
            a1=(x,y+a[0]+l,a[1]+r)
            b0=(x,y+b[0]-l,b[1]-r)
            b1=(x,y+b[0]+l,b[1]+r)
            quad(a0,b0,b1,a1,color)
        for hub in (-.542,.542):
            def rim(k):
                t=k*math.pi/8
                return hub+.343*math.cos(t),.331+.343*math.sin(t)
            for k in range(16):
                edge(rim(k),rim(k+1),.051,INK)
                if not k%2:
                    edge((hub,.331),rim(k),.009,GRAY)
            box(x,y+hub,.331,.15,.07,.069,GRAY)
        a,b,c,d,e=(-.542,.331),(-.24,.87),(-.033,.29),(.324,.78),(.542,.331)
        for v,w in ((a,b),(a,c),(b,c),(c,d),(b,d),(d,e)):
            edge(v,w,.055,paint)
        edge((-.24,.87),(-.29,1.02),.036,INK)
        box(x,y-.29,1.04,.133,.26,.061,INK)
        edge(d,(.29,.98),.041,INK)
        box(x,y+.29,.98,.53,.056,.049,INK)
        for side in (-1,1):
            box(x+.239*side,y+.29,.98,.095,.079,.071,0x2a2830)

    # Parallel parking leaves the centreline around the court unobstructed.
    for j,(x,y,col) in enumerate([(-18,.22,None),(-12,-.25,None),
                                  (-6,-.41,None),(0,-.34,0xe4e4de),
                                  (6,-.05,0x982c27),(12,.19,0x345277),
                                  (17.82,.673,0x454953)]):
        for side in (-1,1):
            stripe((x-2.84,y+side*1.21),(x+2.84,y+side*1.21),.082,.013,LIGHT)
            stripe((x+side*2.84,y-1.18),(x+side*2.84,y+1.18),.072,.013,LIGHT)
        if col is not None:
            vehicle(x,y,col,j%2==0)
    return {'motel_buildings':7,'motel_bays':7,'motel_cars':4}
