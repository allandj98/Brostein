"""Timing lines, Gåsbu gantry and route guidance for the two-way course.

Stations are metres along course.py's 2 m centreline. These are game signs,
not a survey of the actual signposts. Both faces on a shared road are
authored once, then streamed from either direction by the terrain builder.
"""
import numpy as np
from buildings import Surface, typeface


NAVY, BLUE, ICE, WHITE = 0x0B2441, 0x124B79, 0x60E9EE, 0xFFFCED
RED, INK, YELLOW = 0xDF303D, 0x1A252E, 0xFFCE42
STEEL, ALLOY = 0x596976, 0xBFC8C9


def build(features, road, ground, tri):
    p = np.asarray(road, dtype=float)
    letters = typeface()

    def frame(s):
        i = s//2
        v = p[i+1,:2]-p[i-1,:2]
        v /= np.linalg.norm(v)
        return p[i,:2], v, np.array([-v[1], v[0]]), p[i,2]

    def slab(face, x, z, w, h, thick, color, back=STEEL):
        face.box(x,z,w,h,thick/2,thick,color,ALLOY)
        Surface(tri,(face.x,face.y),(-face.nx,-face.ny)).panel(-x,z,w,h,thick/2,back)
        a,b = x-w/2,x+w/2
        y = z-h/2
        l,r = [face.point(u,y,thick/2) for u in (a,b)]
        q,t = [face.point(u,y,-thick/2) for u in (a,b)]
        tri(l,r,t,back)
        tri(l,t,q,back)

    def arrow(face, u, z, turn, d, color, size=.32):
        # Build a filled shaft and triangular head in sign coordinates.
        def xy(x,y):
            return face.point(u+size*(x if not turn else turn*y),
                              z+size*(y if not turn else -turn*x),d)
        for a,b,c in [((0,1),(.86,-.03),(-.86,-.03)),
                      ((-.29,.04),(.29,.04),(.29,-1)),
                      ((-.29,.04),(.29,-1),(-.29,-1))]:
            tri(xy(*a),xy(*b),xy(*c),color)

    def cross(face,u,z,w,d):
        # Nordic cross in a 22:16 rectangle.
        h = w*16/22
        for c,width,off in [(RED,0.,0.),(WHITE,4.,.004),(NAVY,2.,.008)]:
            if not width:
                face.panel(u,z,w,h,d,c)
                continue
            face.panel(u,z,w,width*w/22,d+off,c)
            face.panel(u-3*w/22,z,width*w/22,h,d+off+.001,c)

    def timing(s):
        xy,f,r,z = frame(s)
        slope = (p[s//2+1,2]-p[s//2-1,2])*.25

        def mark(a,u):
            return (*tuple(xy+f*a+r*u), z+slope*a+.026-.028*(u/3.35)**2)

        for row in range(3):
            for col in range(20):
                a,u = (row-1.5)*.32,(col-10)*.32
                l,m,n,q = mark(a,u),mark(a+.32,u),mark(a+.32,u+.32),mark(a,u+.32)
                c = WHITE if (row+col)%2 else INK
                tri(l,m,n,c)
                tri(l,n,q,c)

    def pennant(s,side):
        xy,f,r,z = frame(s)
        base = xy+r*side*4.52
        face = Surface(tri,base,-f)
        slab(face,0,z-.04,.42,.52,.46,INK)
        slab(face,0,z+1.9,.062,3.6,.062,ALLOY)
        # Narrow tapered racing pennant with a wind-bent tip.
        for a,b,u,v,c in [(.60,.76,.42,.44,ICE),(.76,2.83,.44,.60,NAVY),
                           (2.83,2.93,.60,.61,ICE),(2.93,3.49,.61,.62,BLUE),
                           (3.49,3.71,.62,.27,RED)]:
            l,m,n,q = [face.point(i*side,j+z,.046) for i,j in ((0,a),(0,b),(v,b),(u,a))]
            tri(l,m,n,c)
            tri(l,n,q,c)
        cross(face,.30*side,z+3.205,.46,.06)
        for j,ch in enumerate("DRIV"):
            face.text(letters,ch,.25*side,z+2.53-.48*j,.40,.42,.06,WHITE)

    def arch(s):
        xy,f,r,z = frame(s)
        front,back = Surface(tri,xy,-f),Surface(tri,xy,f)
        for side in (-1,1):
            u = 4.45*side
            slab(front,u,z+2.43,.71,5.86,.75,NAVY,NAVY)
            slab(front,u,z+.14,.99,.71,1.07,STEEL)
            slab(front,u,z+.53,.89,.17,.92,ALLOY)
        slab(front,0,z+5.50,9.61,1.30,.78,NAVY,NAVY)
        for face,dest in [(front,"GÅSBU"),(back,"VIKINGSKIPET")]:
            # The return face is seen only after the upper car-park turn.
            face.panel(0,z+6.05,9.61,.10,.403,ICE)
            face.panel(0,z+4.93,9.61,.08,.403,BLUE)
            face.text(letters,dest,0,z+5.49,5.88,.91,.42,WHITE)
            for side in (-1,1):
                u = 4.45*side
                face.panel(u-.28*side,z+2.72,.094,4.22,.397,ICE)
                for j,ch in enumerate("DRIV"):
                    face.text(letters,ch,u,z+3.73-j*.59,.43,.52,.42,WHITE)
                for j in range(3):
                    face.panel(u,z+1.01+j*.15,.47,.072,.413,RED if j==0 else ICE)
                # Sloping shoulders under the lintel leave a 4.1 m clearance
                # at the edge of the roadway and 4.85 m above the rider.
                for length,c,d in [(.90,ICE,.36),(.79,BLUE,.375)]:
                    tri(face.point(side*4.1,z+4.86,d),face.point(side*4.1,z+4.86-length,d),
                        face.point(side*(4.1-length),z+4.86,d),c)
            cross(face,-3.81,z+5.48,.99,.422)
            if face is front:
                face.text(letters,'538',3.78,z+5.67,1.18,.44,.423,WHITE)
                face.text(letters,'MOH',3.78,z+5.25,.84,.30,.423,ICE)
            else:
                arrow(face,3.81,z+5.49,0,.42,ICE,.36)

    def guide(s,label,turn,event=False):
        width = max(2.68,.245*len(label)+1.15)
        # Keep the inside edge entirely outside both carriageways, including
        # the neighbouring arm of the roundabout and the return hairpin.
        for shift in (0,-4,-8,-14,-20):
            xy,f,r,z = frame(s+shift)
            pos = xy+r*(4.7+width/2)
            if all(np.min(np.sum((p[:,:2]-(pos+u*r))**2,axis=1))>4.12**2
                   for u in (-width/2,0,width/2)):
                break
        else:
            return
        face = Surface(tri,pos,-f)
        for sign in (-1,1):
            slab(face,sign*width*.30,z+.5,.088,3.55,.09,ALLOY)
        bg,fg = (NAVY,WHITE) if event else (YELLOW,INK)
        slab(face,0,z+2.12,width,.83,.108,STEEL)
        face.panel(0,z+2.12,width,.83,.065,bg)
        face.panel(0,z+2.12,width-.075,.75,.074,ICE if event else INK)
        face.panel(0,z+2.12,width-.145,.68,.084,bg)
        side = 1 if turn>0 else -1
        arrow(face,side*(width*.5-.47),z+2.12,turn,.098,ICE if event else INK,.246)
        face.text(letters,label,-side*.34,z+2.12,width-1.07,.43,.10,fg)

    timing(8972)
    timing(14812)
    # Place the start board on the central island. The opposite shoulder
    # meets Fartvegen and must stay open to crossing traffic.
    xy,f,r,z = frame(8972)
    start = Surface(tri,xy-r*6.25,-f)
    for u in (-.8,.8):
        slab(start,u,z+.54,.087,2.14,.09,ALLOY)
    slab(start,0,z+1.73,2.73,1.03,.14,NAVY)
    start.panel(0,z+2.19,2.73,.085,.08,ICE)
    start.text(letters,"START",0,z+1.90,2.35,.43,.10,WHITE)
    start.text(letters,"GÅSBUBAKKEN",0,z+1.47,2.32,.29,.10,ICE)
    arch(14812)
    for s in (9004,9020,9038):
        pennant(s,1)
    for s in (14756,14772,14788,14800,14826):
        for side in (-1,1):
            pennant(s,side)

    # Signed approach, descent and city return. Turn signs appear before the
    # junction, leaving enough road to see the exit from the chase camera.
    for s,name,turn in [
        (842,'VANGSVEGEN',1),(1998,'ÅKER ALLÉ',-1),(2592,'SÆLIDVEGEN',-1),
        (3878,'GÅSBU',1),(5640,'INGEBERG',0),(8824,'GÅSBU',0),
        (10562,'GÅSBU',0),(13006,'GÅSBU',0),(17080,'HAMAR',0),
        (22306,'HAMAR',0),(25500,'HAMAR',0),(27408,'SÆLIDVEGEN',1),
        (28040,'VEKTBAKKEN',-1),(29362,'SOLVANGVEGEN',-1),
        (29736,'RINGGATA',-1),(30410,'VANGSVEGEN',-1),
        (31246,'ÅKERSVIKVEGEN',1)]:
        guide(s,name,turn)
    for s,name,turn in [(670,'GÅSBU',0),(8860,'GÅSBUBAKKEN',0),
                        (15638,'VENDING',-1),(15940,'VIKINGSKIPET',0),
                        (22608,'VIKINGSKIPET',0),(31398,'VIKINGSKIPET',0)]:
        guide(s,name,turn,True)
