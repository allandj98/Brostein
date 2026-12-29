"""Verify graph topology and mesh offsets offline with Python 3."""
from collections import defaultdict
from pathlib import Path
from math import dist,isfinite
import csv

data=Path(__file__).resolve().parents[2]/'Content/DrivData'

def rows(suffix):
    with (data/('oslo-free'+suffix+'.csv')).open(encoding='utf8')as f:
        yield from csv.reader(f)

nodes=[(name,tuple(map(float,v))) for i,name,*v in rows('-nodes')]
points=[tuple(map(float,v))for v in rows('')]
edges=list(rows('-edges'))
assert len(nodes)==28 and len(edges)==32 and len(points)==51776
assert len(set(name for name,v in nodes))==len(nodes)
adj=defaultdict(list)
spans=[]
for expected,(key,a,b,tag,start,count)in enumerate(edges):
    i,a,b,start,count=map(int,[key,a,b,start,count])
    assert i==expected and tag in ('climb','urban','coast','ring','forest')
    p=points[start:start+count]
    assert len(p)==count and p[0]==nodes[a][1] and p[-1]==nodes[b][1]
    for u,v in zip(p,p[1:]):
        assert 1.8<dist(u[:2],v[:2])<2.2 and abs(u[2]-v[2])<.4
    adj[a].append(b)
    adj[b].append(a)
    spans.append((start,count))
assert spans[7]==(0,5785)
assert spans[3]==(6629,1336)
seen=set()
todo=[0]
while todo:
    node=todo.pop()
    if node in seen:continue
    seen.add(node)
    todo.extend(adj[node])
assert len(seen)==len(nodes)
route=[0,22,9,23,24,1,24,23,2,18,20,5,21,18,2,19,9,10,11,6,11,12,26,4,26,13,27,14,27,13,26,12,3,25,7,25,16,8,15,8,16,25,3,12,11,10,22,0]
assert all(b in adj[a]for a,b in zip(route,route[1:]))
sc=rows('-scene')
assert next(sc)==[str(2*(len(points)-1))]+['0']*5
groups=[]
total=0
for row in sc:
    total+=1
    assert len(row)==(7 if row[0]=='0'else 9)
    assert all(isfinite(float(v))and abs(float(v))<100000 for v in row[:8])
    if row[0]!='0':continue
    i=int(row[2])
    if int(row[1]):groups.append([i,0])
    assert groups[-1][0]+groups[-1][1]==i and 2<=float(row[3])<=12
    groups[-1][1]+=1
assert groups==[list(v)for v in sorted(spans)] and total<300000
print('Oslo Free Ride OK',len(nodes),'nodes',len(edges),'edges',2*(len(points)-len(edges)),'m',total+1,'scene rows')
