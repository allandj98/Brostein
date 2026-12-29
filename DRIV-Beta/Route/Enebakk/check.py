"""Regression check for the two packaged Enebakk CSV files (offline)."""
from collections import Counter
import csv
import numpy as np
from course import OUTPUT,report

p=np.loadtxt(OUTPUT/'enebakk.csv',delimiter=',')
assert p.shape==(41743,3) and np.isfinite(p).all()
assert report(p)==833.4
steps=np.diff(p,axis=0)
assert np.max(np.abs(np.linalg.norm(steps[:,:2],axis=1)-2.))<.011
assert np.max(np.abs(steps[:,2]))<.24
assert 250.<np.linalg.norm(p[0,:2]-p[-1,:2])<260.
with (OUTPUT/'enebakk-scene.csv').open(encoding='utf8') as f:
    data=csv.reader(f)
    assert next(data)==['83484','0','0','0','0','0']
    for i in range(len(p)):
        row=next(data)
        assert row[:3]==['0',str(int(i==0)),str(i)]
        assert len(row)==7 and 3.3<float(row[3])<3.6
        assert int(row[4])<512 and all(abs(float(s))<=1.95 for s in row[5:])
    counts=Counter()
    tiles={}
    trees=[]
    buildings=[]
    for row in data:
        kind=int(row[0])
        counts[kind]+=1
        assert len(row)==9 and kind in (1,2,3,4,5,6,7,14,15,17,18,19,24),row
        if kind==19:
            x,y,size=int(row[1]),int(row[2]),int(row[4])
            assert size in (8,16,32,64,128) and x%size==y%size==0
            assert (x,y,size) not in tiles
            tiles[x,y,size]=(int(row[8]),*[float(row[k]) for k in (3,5,6,7)])
        elif kind in (1,2,3):trees.append((kind,*map(float,row[1:4])))
        elif kind in (4,5,6,7):buildings.append(list(map(float,row[1:8])))
    assert 180000<len(tiles)<225000 and counts[24]==19
    assert np.isfinite(list(tiles.values())).all() and np.isfinite(buildings).all()
    assert counts[1]+counts[2]<=3000 and counts[3]>20000
    assert len(buildings)>=900 and sum(counts.values())+len(p)<350000
    # Test both road edges and riding lines against the two triangles of
    # the actual terrain mesh. An abrupt hairpin can approach a bank twice.
    direction=np.gradient(p[:,:2],axis=0)
    normal=direction[:,::-1]*[-1.,1.]/np.linalg.norm(direction,axis=1)[:,None]
    for offset in (-3.3,-1.52,0.,1.52,3.3):
        clear=[]
        for (x,y),top in zip(p[:,:2]+normal*offset,p[:,2]):
            for size in (8,16,32,64,128):
                x0,y0=int(x//size)*size,int(y//size)*size
                tile=tiles.get((x0,y0,size))
                if tile:
                    k,a,b,d,e=tile
                    u,v=(x-x0)/size,(y-y0)/size
                    level=a+u*(b-a)+v*(d-b) if u>v else a+v*(e-a)+u*(d-e)
                    clear.append(top-level-.028*(offset/3.35)**2)
                    break
            else:raise AssertionError((x,y))
        print('Min clearance for offset',offset,round(min(clear),3),'at',np.argmin(clear)*2)
        assert min(clear)>.01
    for kind,x,y,z in trees:
        for size in (8,16,32,64,128):
            x0,y0=int(x//size)*size,int(y//size)*size
            tile=tiles.get((x0,y0,size))
            if tile:
                k,a,b,d,e=tile
                assert k!=7
                if kind==3:
                    u,v=(x-x0)/size,(y-y0)/size
                    level=a+u*(b-a)+v*(d-b) if u>v else a+v*(e-a)+u*(d-e)
                    assert abs(z+.63-level)<.002
                break
        else:raise AssertionError((x,y,z))
    # Exact oriented-box clearance even when the road loops back on itself.
    stations=[]
    for x,y,z,a,l,w,h in buildings:
        delta=p[:,:2]-[x,y]
        distances=delta[:,0]**2+delta[:,1]**2
        stations.append(distances.argmin()*2)
        local=delta[distances<40000.]@[[np.cos(a),-np.sin(a)],[np.sin(a),np.cos(a)]]
        assert np.min(np.linalg.norm(np.maximum(abs(local)-[l/2,w/2],0.),axis=1))>5.,(x,y)
    east = [s for s in stations if 35290 <= s < 61884]
    assert len(east) >= 1200
    for lo, hi, minimum in [(37568, 40000, 170), (47500, 49900, 45), (55500, 60400, 470)]:
        assert sum(lo <= s < hi for s in east) >= minimum, (lo, hi)
    print('Eastern buildings', len(east))
    print('Buildings near endpoints',sum(s<1500 for s in stations),sum(s>81984 for s in stations))
    print('Enebakk OK',counts)


# Runtime furniture replaces the baked legacy stops and generic place signs.
with (OUTPUT/'enebakk-roadside.csv').open(encoding='utf8') as f:
    records=list(csv.reader(f))
assert all(len(row)==5 for row in records)
assert Counter(r[0] for r in records)==dict(bus=263,municipality=7,place=28,food=2,shop=20,sport=1,metro=6)
assert [(int(r[1]),r[4]) for r in records if r[0]=='municipality']==[
    (12708,'Lørenskog'),(20578,'Rælingen'),(20808,'Lillestrøm'),(21398,'Rælingen'),
    (37568,'Enebakk'),(64736,'Nordre Follo'),(72486,'Oslo')]
bus=set()
for kind,s,d,a,label in records:
    assert 0<int(s)<83484 and np.isfinite(float(d)+float(a)) and 0<len(label)<=48
    if kind=='bus':
        assert 6.64<=abs(float(d))<=10.8
        bus.add(int(s))
assert {'Haugerud','Dr. Food','Fjerdingby Pizza & Grill','Marikollen idrettspark',
        'Extra Finstadjordet','REMA 1000 Løkenhagen'}<={r[4] for r in records}
east_stops=[row for row in records if row[0]=='bus' and 35290<=int(row[1])<61884]
assert len(east_stops)==70
assert {'Flatebysenteret','Vågsenteret','Vestby bru'} <= {row[4] for row in east_stops}
bare=set(map(int,(OUTPUT/'enebakk-stops.csv').read_text().splitlines()))
assert len(bare)==37 and bare<=bus
print('Roadside layer OK',len(records),'locations,',len(bare),'sign-only stops')
