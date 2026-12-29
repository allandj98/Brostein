"""Street dressing for the new Oslo links, in the same metre frame as the surveyed roads."""
import math
import random
from collections import defaultdict


def decorate(rows, edges):
    # Existing roads and the edges of their junctions take priority over furniture.
    roads, taken = defaultdict(list), defaultdict(list)
    def cell(x, y):
        return math.floor(x/32), math.floor(y/32)
    def near(index, x, y):
        i, j = cell(x, y)
        for a in range(i-1, i+2):
            for b in range(j-1, j+2):
                yield from index.get((a,b), ())
    for *_, path in edges:
        for x,y,_ in path:
            roads[cell(x,y)].append((float(x),float(y)))
    for row in rows:
        if row.startswith(('19,','0,')):
            continue
        q=row.split(',')
        if len(q)!=9:
            continue
        x,y=float(q[1]),float(q[2])
        radius=min(23.,.53*math.hypot(float(q[5]),float(q[6]))) if q[0] in ('4','5','6','7') else 1.
        taken[cell(x,y)].append((x,y,radius))
    seed=random.Random(1898)

    def place(kind, j, side, offset, radius, a=0., b=0., c=0., label='-', turn=0., dz=-.43):
        x,y,z=path[j]
        u,v,_=path[j+1]-path[j-1]
        phi=math.atan2(v,u)
        x-=side*offset*math.sin(phi)
        y+=side*offset*math.cos(phi)
        if any((x-u)**2+(y-v)**2 < (4.15+radius)**2 for u,v in near(roads,x,y)):
            return
        if any((x-u)**2+(y-v)**2 < (r+radius)**2 for u,v,r in near(taken,x,y)):
            return
        rows.append(f'{kind},{x:.3f},{y:.3f},{z+dz:.3f},{phi+turn:.4f},{a:.2f},{b:.2f},{c:.3f},{label}')
        taken[cell(x,y)].append((x,y,radius))

    # Valle, Grenseveien and the links to Galgeberg / Oslo gate / Carl Berner.
    # Bjørvika uses the individually modelled waterfront instead.
    for ix in (0,1,29,31):
        path=edges[ix][-1]
        for j in range(8,len(path)-7,17):
            side=-1 if j%2 else 1
            place(15,j,side,4.78,.25,turn=-side*math.pi/2,dz=-.06)
        for side in (-1,1):
            for j in range(9 if side>0 else 12,len(path)-7,7):
                if seed.random()<.22:
                    continue
                place(2,j,side,seed.uniform(7.3,9.3),1.8,seed.uniform(6.8,11.4),
                      seed.uniform(1.65,2.64),seed.randrange(2000,19000),turn=seed.uniform(-2.,2.))
            for j in range(17,len(path)-16,22):
                if seed.random()<.27:
                    continue
                place(6,j,side,seed.uniform(22.,26.),12.,seed.uniform(14.,20.),
                      seed.uniform(9.,12.),seed.choice([9,12,15,18]),dz=-.9)
            for j in range(25,len(path)-18,71):
                place(17,j,side,6.8,1.75,turn=math.pi if side<0 else 0,dz=-.22)
        if ix==0:
            place(24,13,1,5.58,.9,0.,2.18,0.,'VALLE HOVIN',dz=-.12)
            place(13,98,1,5.58,.9,0.,2.25,0.,'GRENSEVEIEN',dz=-.12)
        for j in range(27,len(path)-24,112):
            for step in range(8):
                k=j+step*2
                place(14,k,-1,5.62,.27,4.,path[k+2][2]-path[k][2],1.,dz=-.09)
