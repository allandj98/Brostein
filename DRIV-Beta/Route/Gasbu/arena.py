"""Build the Gåsbu edition of Vikingskipet from the shared HAM2 hall.

Run python arena.py <output.bin>. X is the track axis pointing out of the
hall. Ground level is 128 m. The exterior plaza is part of the road tiles.
No textures, network, third-party photographs or font files are needed.
"""
from pathlib import Path
import struct
import sys
import math
import numpy as np

SOURCE = Path(__file__).resolve().parents[2] / 'Content/DrivData/hamar-arena.bin'
FACE = np.dtype([('rgb','<u4'), ('vertices','<f4',(3,3))])
MESH = bytearray()
WHITE, RED, NAVY, INK = 0xf7fdff, 0xed1749, 0x132f55, 0x1d3041
ZINC, METAL, SKY, GLASS = 0xb0c1cc, 0x748997, 0x8de7f4, 0x467393


def quad(a,b,c,d,col):
    MESH.extend(struct.pack('<I9fI9f',col,*a,*b,*c,col,*a,*c,*d))


def beam(a,b,w,h,col):
    """Full rectangular section including end caps, long axis a → b."""
    a,b = np.asarray(a),np.asarray(b)
    along = b-a
    across = np.array([-along[1],along[0],0.])
    if np.linalg.norm(across)<.0001:
        across = np.array([1.,0.,0.])
    up = np.cross(along,across)
    across *= .5*w/np.linalg.norm(across)
    up *= .5*h/np.linalg.norm(up)
    ring = [-across-up,across-up,across+up,-across+up]
    for i,j in zip(ring,ring[1:]+ring[:1]):
        quad(a+i,a+j,b+j,b+i,col)
    quad(*(a+i for i in reversed(ring)),col)
    quad(*(b+i for i in ring),col)


def box(x,y,z,s,t,h,col):
    beam((x-s*.5,y,z),(x+s*.5,y,z),t,h,col)


def plate(x,y,z,s,h,col,axis='x',normal=-1):
    """Centre of vertical panel with stated dimensions and surface normal."""
    at = lambda a,b:(x,y+a,z+b) if axis=='x' else (x+a,y,z+b)
    a,b = (.5*s*normal*(1 if axis=='x' else -1),.5*h)
    quad(at(-a,-b),at(a,-b),at(a,b),at(-a,b),col)


# Segment strokes in a five-by-seven grid, including Nordic accents.
FONT = dict(V='HHHHHA4', K='HIKOKIH', G='F88NHHE', N='HPPLJHH',
            S='F88E11U', R='UHHUKIH', Å='4AHHVHH', P='UHHU888',
            T='V444444', L='888888V', I='E44444E', B='UHHUHHU',
            A='4AHHVHH', M='HRLLHHH', U='HHHHHHE', F='V88U888',
            J='1111HHE', E='V88U88V', O='EHHHHHE', H='HHHVHHH',
            D='UHHHHHU', Y='HHHA444')
FONT.update({'1':'4C4444E','9':'EHHF11E','4':'26AIV22',' ':''})
# For lettering, right is +y facing +x, or +x facing -y.
def legend(x,y,z,title,width,col,axis='x',normal=-1):
    scale = width/(6*len(title)-1)
    for i,ch in enumerate(title):
        if ch=='Å':
            off=((i*6+2.5)*scale-width/2)*normal
            plate(x+(off if axis=='y' else 0), y-(off if axis=='x' else 0),
                  z+4.23*scale,scale,scale*.86,col,axis,normal)
        for j,row in enumerate(FONT[ch]):
            for k in range(5):
                if not int(row,32)&(16>>k):
                    continue
                off = ((i*6+k+.5)*scale-width/2)*normal
                plate(x+(off if axis=='y' else 0), y-(off if axis=='x' else 0),
                      z+(3-j)*scale,scale*1.013,scale*1.013,col,axis,normal)


def glass(x,y,z,w,h,axis,normal,light):
    # Reflections occupy adjacent trapezoids rather than coplanar overlays.
    at = lambda a,b:(x,y+a,z+b) if axis=='x' else (x+a,y,z+b)
    a = .5*w*normal*(1 if axis=='x' else -1)
    b = .5*h
    quad(at(-a,-b),at(a,-b),at(a,-b*.09),at(-a,b*.2),0x294c68 if light else 0x1d354b)
    quad(at(-a,b*.2),at(a,-b*.09),at(a,b),at(-a,b),0x80adc0 if light else GLASS)


def nordic(x,y,z,w,h,col,cross,edged=True):
    # A vertical hanging banner, hoist at the top. Walk triangles along
    # the folds so the cloth catches the hall lighting as the camera passes.
    for i in range(16):
        a,b = i/16.,(i+1)/16.
        def point(t,s):
            f = math.sin(6*math.pi*t+.6*s)
            return x+(t-.5)*w, y+.14*f*(.35+.65*s), z-h*s+.05*f*s
        for t,u in zip((0,.27,.32,.41,.46),(.27,.32,.41,.46,1)):
            mid = abs(i-7.5)
            stripe = mid<1 or t==.32
            edge = edged and (mid<2 or t in (.27,.41))
            quad(point(a,t),point(b,t),point(b,u),point(a,u),
                 cross if stripe else WHITE if edge else col)


def ceiling(x,y,sheet):
    # Pick a point on the original triangular underside, avoiding rods
    # poking through the tapered zinc skin on the narrow ends.
    a,b,c=sheet.transpose((1,0,2))
    u,v=b-a,c-a
    q=np.array((x,y))-a[:,:2]
    det=u[:,0]*v[:,1]-v[:,0]*u[:,1]
    i=(q[:,0]*v[:,1]-v[:,0]*q[:,1])/det
    j=(u[:,0]*q[:,1]-q[:,0]*u[:,1])/det
    inside=(i>=-1.e-4)&(j>=-1.e-4)&(i+j<=1.0001)
    return (a[:,2]+i*u[:,2]+j*v[:,2])[inside].min()


def lane_portals(sheet):
    # Existing blue connector runs through the glass fire doors at ±99.
    for side in (-1,1):
        x=side*101.4
        box(x,0,133.95,4.95,11.8,.28,INK)
        for s in (-1,1):
            y=s*5.27
            box(x,y,130.7,4.95,.26,6.14,ZINC)
            for u in range(3):
                glass(x+(u-1)*1.6,y+s*.15,130.55,1.51,4.95,'y',s,u%2)
            box(x,y,128.37,5.02,.5,.92,INK)
            for k in range(6):
                box(side*103.18,y-s*.84,130.15+.54*k,.46,1.55,.5,0x557484)
            box(side*103.66,y-s*.84,130.72,.36,1.9,5.63,NAVY)
            box(side*103.86,y-s*.84,130.72,.06,.19,5.34,SKY)
            for p in (-1,1):
                box(x+1.34*p,s*2.35,133.75,.28,4.2,.14,WHITE)
            for k in range(2):
                box(side*105.2,y+s*(k*1.2),128.54,.26,.26,1.38,INK)
                box(side*105.2,y+s*(k*1.2),128.94,.29,.29,.14,WHITE)
        box(side*103.76,0,133.3,.39,11.3,1.62,NAVY)
        box(side*103.99,0,134.04,.08,11.3,.095,RED)
        legend(side*104.01,0,133.25,'VIKINGSKIPET',9.95,WHITE,normal=side)
        # Internal wayfinding, overhead and above the camera.
        box(side*57.08,.14,133.42,.35,9.52,1.12,NAVY)
        box(side*57.08-.21,.14,132.9,.08,9.52,.09,SKY)
        legend(side*57.08-.22,.14,133.43,'GÅSBU' if side==1 else 'HAMAR',3.34,WHITE)
        for s in (-1,1):
            for h in (1,-1):
                beam((side*57.08-.27,3.48*s,133.43),(side*57.08-.27,3.04*s,133.43+h*.33),.08,.14,SKY)
        for k in range(7):
            x=side*(60+6*k)
            # Slim baffles and lintels break up the otherwise dark passage.
            box(x,.14,133.61,.31,9.2,.18,METAL)
            for s in (-1,1):
                box(x,s*2.4,133.46,.3,3.2,.145,WHITE)
                box(x, .18+s*3.93,130.44,.19,.22,5.18,ZINC)
                box(x, .18+s*3.93,129.39,.26,.27,.25,RED)
            for s in (-1,1):
                glass(x+s*1.46,4.836,131.55,2.83,3.42,'y',-1,(s+k)%2)
            if k<6:
                box(x+side*3.01,4.22,128.42,6.,.19,.8,0x375772)
                box(x+side*3.01,4.22,128.86,6.,.23,.084,SKY)
        # Large wired team flags, supported by the timber ribs.
        for i,(bg,fg,edge) in enumerate(((RED,NAVY,True),(0x2663bc,0xffca33,False),
                                          (WHITE,0x1760a0,False),(RED,WHITE,False),
                                          (0x204498,RED,True))):
            x=side*(6+12*i)
            y=4.25-.008*i
            beam((x-1.65,y,138.25),(x+1.65,y,138.25),.075,.085,METAL)
            for t in (-1,1):
                z=ceiling(x+1.43*t,y,sheet)
                box(x+1.43*t,y,(z+138.25)/2,.034,.034,z-138.25,METAL)
            nordic(x,y,138.21,3.,4.24,bg,fg,edge)


def facade(edges):
    # West curtain wall with variable-height blinds, central vestibule,
    # and raking concrete supports carrying the timber-frame end reaction.
    for x in range(-51,52,3):
        for z,h in [(129.26,2.64),(131.52,1.68),(133.34,1.76)]:
            glass(x,-87.94,z,2.9,h,'y',-1,(x//3)%4!=2)
        box(x-1.5,-87.96,131.05,.095,.195,6.68,INK)
        if x%12==0:
            box(x,-90.12,127.84,2.8,5.2,.47,0xa4a9a8)
            beam((x,-92.43,128),(x,-88.14,134.8),.63,.56,0xc3c6c3)
            box(x,-92.49,128.33,.95,.92,.68,METAL)
    for z in (130.64,132.43,134.28):
        box(0,-88.09,z,105.1,.21,.15,INK)
    box(0,-90.96,131.39,32.,5.12,.39,0x506575)
    box(0,-93.56,131.8,32.,.23,1.2,NAVY)
    legend(0,-93.72,131.8,'VIKINGSKIPET',10.,WHITE,'y',-1)
    for x in (-14,-10,-7,-4,4,7,10,14):
        box(x,-91.92,129.4,.14,.14,3.95,ZINC)
        box(x,-90.1,131.15,.25,3.14,.09,WHITE)
    for x in (-8,8):
        for k in (-1,1):
            glass(x+k*.81,-91.73,129.43,1.51,3.,'y',-1,k==1)
            box(x+k*.22,-91.78,129.33,.049,.15,.64,ZINC)
            box(x+k*1.81,-89.86,129.44,.18,3.85,3.,GLASS)
        box(x,-91.8,129.58,.15,.14,3.1,ZINC)
        box(x,-91.8,130.99,3.8,.14,.2,INK)
    for side in (-1,1):
        # Buttresses and openings visible through the long sweep of
        # the stadium roof on both short ends.
        for j in range(-7,8):
            y=-40+2.94*j
            glass(side*108.51,y,129.54,2.82,3.19,'x',side,j%3!=0)
            glass(side*108.51,y,132.59,2.82,2.64,'x',side,j%3==1)
            box(side*108.52,y-1.47,131.06,.21,.13,6.45,INK)
            if j%4==0:
                beam((side*111.4,y,127.8),(side*108.77,y,134.71),.61,.51,0xb3bbb9)
                box(side*111.34,y,128.13,1.4,1.46,.65,METAL)
        for z in (128.06,131.18,134.06):
            box(side*108.72,-40,z,.32,44.1,.24,METAL)
        # Recessed service access linking the two angled wall sections.
        box(side*103.8,-11.03,130.2,9.4,12.68,4.61,0x647984)
        box(side*103.8,-11.03,132.59,9.81,13.05,.21,INK)
        box(side*108.56,-11.03,130.11,.38,6.96,4.63,INK)
        for i in range(3):
            box(side*108.83,-11.03,130.32+.37*i,.22,6.36,.22,GLASS)
        # Roof lips on the west and east made from the original eave offsets.
        for y in (-1,1):
            for x in range(0,120,6):
                a,b=side*x,side*(x+6)
                vy=lambda v:-40+y*float(np.interp(v,edges[0],edges[1]))
                for z,h,tone in ((134.54,.3,0x374657),(135.13,.1,WHITE)):
                    beam((a,vy(x),z),(b,vy(x+6),z),.29,h,tone)
                # Cantilever ends with a recessed structural reveal.
                if x in (96,102,108):
                    beam((a,vy(x),134.5),(a,vy(x)-y*4.1,132.94),.29,.28,METAL)
    # Pale interlocked staves at the end of the building.
    box(-116.,-29.5,127.94,5.8,11.,.23,0x979e97)
    for j in range(-3,4):
        for s in (-1,1):
            beam((-116+j*.67,-29.5+s*4.12,128.),
                 (-116-j*.67+.135*s,-29.5-s*3.27,138.2),.27,.23,
                 0xe5e2cc if s==1 else 0xc6c8bd)
        for s in (-1,1):
            beam((-116+j*.67,-29.5+s*4.1,128.),
                 (-116+j*.67,-29.5+s*4.25,128.46),.35,.34,METAL)
    for j in (-1,1):
        for d in (-1,1):
            beam((-116+j*2.08,-29.5+d*4.12,128.),(-116+j*2.08,-29.5-d*3.27,138.2),.24,.23,WHITE)


def trackside():
    # Modular raised officials' platform facing the finish straight.
    x=21.
    box(x,-20.58,128.65,13.1,3.8,1.13,NAVY)
    box(x,-20.58,129.23,13.35,4.12,.14,ZINC)
    box(x,-20.58,132.51,13.58,4.3,.21,0x4d6178)
    box(x,-18.38,132.27,13.55,.13,.55,INK)
    legend(x,-18.29,132.26,'HAMAR',1.89,WHITE,'y',1)
    for x0 in (x-6.5,x-3.25,x,x+3.25,x+6.5):
        box(x0,-18.96,130.82,.13,.11,3.09,ZINC)
        box(x0,-22.25,130.82,.13,.11,3.09,ZINC)
        box(x0,-20.62,132.35,.16,3.12,.14,WHITE)
    for j in range(4):
        x0=x+3.25*(j-1.5)
        glass(x0,-22.23,130.75,3.21,2.8,'y',-1,j%2)
        box(x0,-19.31,130.04,3.22,.91,.11,0x9aa4a2)
        box(x0,-18.99,129.7,3.21,.19,.65,0x266478)
        # Seated timekeepers with headset and back of timing monitor.
        box(x0,-20.36,129.81,.73,.49,1.03,INK)
        box(x0,-20.16,130.43,.62,.39,.81,0x276b9b if j%2 else 0xd61b45)
        box(x0,-20.13,130.94,.298,.313,.371,0xeac1a5)
        box(x0,-20.13,131.1,.33,.33,.15,0x614f46)
        box(x0,-20.13,131.2,.381,.11,.048,INK)
        for k in (-1,1):
            box(x0+k*.18,-20.13,130.99,.07,.2,.2,INK)
            box(x0+k*.41,-19.94,130.32,.17,.62,.23,0x275e8d)
        box(x0+.35,-19.41,130.25,.068,.14,.35,METAL)
        box(x0+.35,-19.45,130.53,.67,.105,.39,INK)
        box(x0+.35,-19.392,130.53,.106,.018,.068,ZINC)
    # Suspended paired projector bars keep the finish plane visible.
    for side in (-1,1):
        x=side*39
        beam((x,-4.65,129.2),(x,-4.65,131.31),.11,.11,INK)
        box(x,-4.65,131.31,.29,.41,.32,0xefc650)
        box(x,-4.92,131.31,.23,.2,.235,INK)
        box(x,-5.045,131.31,.16,.06,.16,GLASS)
        # Reflected architectural stripes on the ice of the straight.
        for k in range(-51,52,6):
            y=-40+side*30.67
            x0=k+.16*side
            quad((x0-1.6,y-.32,128.049),(x0+.45,y-.32,128.049),
                 (x0+1.6,y+.32,128.049),(x0-.45,y+.32,128.049),0xf5fbff)
        # Narrow red timing datum across each skating straight.
        y=-40+side*30.06
        box(39,y,128.06,.064,10.4,.007,0xee3157)
    for i in range(3):
        for j in range(30):
            x=(i-1)*.22
            y=(j-14.5)*.22
            quad((x-.11,y-.11,128.033),(x+.11,y-.11,128.033),
                 (x+.11,y+.11,128.033),(x-.11,y+.11,128.033),
                 WHITE if (j+i)%2 else NAVY)
    # A sports banner and contrasting gold pinstripe on the long back wall.
    for x in (-36,0,36):
        box(x,-85.2,136.09,24,.17,2.68,0xb91c46 if x else NAVY)
        legend(x,-85.05,136.08,'HAMAR 1994' if x else 'VIKINGSKIPET',18,WHITE,'y',1)
        box(x,-85.04,134.87,23.7,.12,.06,0xe8bf65)
        for k in (-1,1):
            box(x+11*k,-85.25,137.84,.1,.12,1.48,ZINC)
    # Nordic and Dutch colours on the crowd railing. Leave every aisle open.
    for i,x in enumerate((-46,-31,-14,14,31,46)):
        if i%3==1:
            for k,tint in enumerate((0x114d94,WHITE,0xe34331)):
                plate(x,3.86,128.36+k*.26,2.13,.26,tint,'y',-1)
        else:
            for j,tone in ((0,RED),(1,WHITE),(2,NAVY)):
                y=3.87-j*.018
                if j==0:
                    plate(x,y,128.64,2.12,.82,tone,'y',-1)
                else:
                    plate(x,y,128.64,2.12,.28 if j==1 else .13,tone,'y',-1)
                    plate(x+.36,y-.006,128.64,.26 if j==1 else .12,.82,tone,'y',-1)


def zinc_and_lights(src):
    # Secondary seams are interpolated from the existing curved shell.
    # Top skin and its underside use separate colours.
    colour=src['rgb']
    pts=src['vertices']
    for tone,new in ((0x556370,0x91a4b3),(0x52606b,0x899eaf),
                     (0x83949e,0xc4d0d8),(0x778994,0xb3c3cc)):
        colour[colour==tone] = new
    for tri in pts[np.isin(colour,[0xc4d0d8,0xb3c3cc])]:
        if np.ptp(tri[:,0]) < .5:
            continue
        # One vertical batten per eave sector; the original mesh repeats
        # two triangles per panel.
        a,b,d = tri
        for v,w in ((a,b),(b,d),(d,a)):
            if abs(v[0]-w[0])<.01 and v[0] == tri[:,0].min():
                v1=np.array(v)+[0,0,.074]
                w1=np.array(w)+[0,0,.074]
                beam(v1,w1,.072,.08,METAL)
    # Light fixtures with twin lamps and a shared grey extrusion.
    i=0
    for k in np.flatnonzero((colour==0xf4fdff)&(pts[:,:,2].min(1)>136)):
        if k<i or k>=37000:
            continue
        rows = pts[k:k+12]
        lo,hi=rows.min((0,1)),rows.max((0,1))
        if not np.allclose(hi-lo,[1.72,.71,.13],atol=.02):
            continue
        i=k+12
        x,y,z=(lo+hi)*.5
        box(x,y,z+.124,2.11,.83,.18,METAL)
        for t in (-1,1):
            box(x,y+.17*t,z-.1,1.66,.24,.09,WHITE)
            box(x+t*.62,y,z+.35,.05,.052,.64,INK)
    # Continuous pendant rail carrying the two rows of lamps.
    for x in range(-45,46,6):
        beam((x,-77.12,134.71),(x,-77.12,138.81),.05,.05,METAL)
        beam((x,-77.12,134.7),(x+5.94,-77.12,134.7),.175,.14,WHITE)


def build():
    src=np.fromfile(SOURCE,dtype=FACE)
    # HAM2 base assets share no index. Validate the seam between the last
    # indoor banner and the first terrain slab before excluding the old
    # artificial lake, car parks, trees, and grass.
    boundary=np.flatnonzero(np.ptp(src['vertices'][:,:,0],axis=1)>1600)
    if len(boundary)!=2 or int(boundary[0])!=100086:
        raise ValueError('Review the shared hall boundary for this asset version')
    src=src[:boundary[0]].copy()
    sheet=src['vertices'][np.isin(src['rgb'],[0x556370,0x52606b])].reshape(-1,3)
    ribs=np.unique(sheet[(sheet[:,1]<-40.) & (sheet[:,0]>=0.) &
                         np.isclose(sheet[:,2],134.8)],axis=0)
    assert len(ribs)==22
    edges=ribs[:,:2].copy().T
    edges[1]=-edges[1]-40.
    MESH.clear()
    zinc_and_lights(src)
    facade(edges)
    lane_portals(src['vertices'][np.isin(src['rgb'],[0x91a4b3,0x899eaf])])
    trackside()
    assert len(MESH)%40==0
    more=np.frombuffer(MESH,dtype=FACE)
    assert np.isfinite(more['vertices']).all()
    a,b,d=more['vertices'].transpose(1,0,2)
    assert np.min(np.linalg.norm(np.cross(b-a,d-a),axis=1))>1.e-6
    # New solids below the four-metre clear height stay off the riding strip.
    area=(more['vertices'][:,:,1].min(1)<3.35)&(more['vertices'][:,:,1].max(1)>-3.35)
    area&=(more['vertices'][:,:,2].min(1)<132)&(more['vertices'][:,:,2].max(1)>128.05)
    assert not area.any(), more[area][:3]
    # Replace exactly one of the old open equipment tables with the
    # officials' booth. Other tables on the infield are not touched.
    centre=src['vertices'].mean(axis=1)
    table=((abs(centre[:,0]-21)<4)&(abs(centre[:,1]+20.5)<2)&
           (centre[:,2]>128.09)&(centre[:,2]<130.))
    assert table.sum()==96
    out = src[~table].tobytes()+MESH
    assert len(out)<7950000
    return out


if __name__=='__main__':
    data=build()
    target=Path(sys.argv[1])
    if target.resolve()==SOURCE:
        raise ValueError('Keep the original shared hall')
    target.write_bytes(data)
    print(f'{target.name}: {len(data)//40} faces, {len(data)} bytes')
