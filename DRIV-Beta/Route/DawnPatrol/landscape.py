"""Offline scenery bake for Oslo Dawn Patrol using the shared Oslo renderer."""
from pathlib import Path
import sys
import json
import numpy as np
import cv2

HERE = Path(__file__).resolve().parent
BASE = HERE.parent.parent
sys.path.insert(0, str(BASE / 'Route/Maridalen'))
import scene

BOUNDS = (10.71, 59.751, 10.87, 59.923)
PLATES = [(82,'OSLO DAWN PATROL'),(1780,'SPORTSPLASSEN'),(3180,'HOLTET'),
          (5582,'SÆTER'),(7390,'HAUKETO'),(9820,'PRINSDAL'),
          (11710,'KOLBOTN'),(14288,'GJERSJØEN'),(15664,'SVARTSKOG'),
          (15842,'BEVAR SVARTSKOG'),(18144,'SVARTSKOG'),(19872,'INGIERSTRAND'),
          (23014,'INGIERSTRAND BAD'),(24230,'BESTEMORSTRANDA'),(26268,'HVERVENBUKTA'),
          (26714,'LJAN'),(28790,'SOLVEIEN'),(32658,'KONGSVEIEN')]


def read_map(src):
    cache = src/'osm.json'
    if not cache.exists():
        raw = scene.parse(src/'Oslo.osm.gz', BOUNDS)
        cache.write_text(json.dumps(raw,separators=(',',':')),encoding='utf8')
        return raw
    return json.loads(cache.read_text(encoding='utf8'))


def terrain(src, features):
    dtm = np.load(src/'dem.npy')
    # OSM uses directed coastlines instead of a closed sea polygon here.
    # Convert the continuous low water area in the DTM to a land-cover mask.
    mask = (dtm < .22).astype(np.uint8)
    contours, _ = cv2.findContours(mask,cv2.RETR_LIST,cv2.CHAIN_APPROX_SIMPLE)
    for loop in contours:
        if cv2.contourArea(loop)<25 or cv2.contourArea(loop,oriented=True)>0:continue
        xy = loop.reshape(-1,2)
        e, n = ((xy+[.5,.5])*[10.,-10.]+[259000.-scene.E0,6652000.-scene.N0]).T
        points = np.column_stack((e*scene.S+n*scene.C,e*scene.C-n*scene.S))
        features.append((7,points,False,'Oslofjorden'))
    dtm = dtm.astype(float)
    # Preserve open water at Gjersjøen and Kolbotntjernet. Modelled still
    # surfaces use the local median elevation of the measured lake cells.
    for level in (40.3,95.3):
        shallow = np.abs(dtm-level)<.19
        count, component, areas, _ = cv2.connectedComponentsWithStats(shallow.astype('uint8'))
        for idx in range(1,count):
            if areas[idx,cv2.CC_STAT_AREA]>800:
                dtm[component==idx] = level+.24
    rows,cols = dtm.shape
    def height(x,y):
        e = scene.E0+x*scene.S+y*scene.C
        n = scene.N0+x*scene.C-y*scene.S
        b = max(0,min(cols-1.001,(e-259000.)*.1-.5))
        a = max(0,min(rows-1.001,(6652000.-n)*.1-.5))
        i,j = int(a),int(b)
        a,b = a-i,b-j
        h = (dtm[i,j]*(1-b)+dtm[i,j+1]*b)*(1-a)+(dtm[i+1,j]*(1-b)+dtm[i+1,j+1]*b)*a
        # scene.ground offsets remote terrain by 24 cm under the road bed.
        return .24 if h<.25 else h
    return height


def clear(src, path, data, sampler):
    target = src/'dawn-patrol-scene.csv'
    rows = target.read_text(encoding='utf8').splitlines()
    assert rows[0] == '35558,0,0,0,0,0'
    output = ['35558,1,0,0,0,0']
    for row in rows[1:]:
        kind, x, y, rest = row.split(',',3)
        if kind not in ('0','19'):
            x,y = float(x),float(y)
            if np.hypot(x+5592.483,y-5215.5352) < 20.:continue
            if -7100<x<-5500 and 4500<y<5600 and kind in ('1','2','3','9','15','17'):
                delta = path[:969,:2]-[x,y]
                i = np.argmin(np.einsum('ij,ij->i',delta,delta))
                if 0<i<968:
                    dx,dy = path[i+1,:2]-path[i-1,:2]
                    side = (delta[i,0]*dy-delta[i,1]*dx)/np.hypot(dx,dy)
                    if (56<=i*2<=624 and -15.5<side<-5.4) or (952<=i*2<=1828 and -18.5<side<-7.):continue
        output.append(row)
    return_verge(output, path, data, sampler)
    target.write_text('\n'.join(output)+'\n',encoding='utf8')


def return_verge(rows, path, data, sampler):
    """Continue the shared baker's near trees after the long route hits its cap.
    Reuse the mapped building, footpath and road masks. Keep the seaward side
    clear at the beaches and the top of the return climb.
    """
    from random import Random
    random = Random(540)
    west = np.floor(path.min(axis=0)[:2]-100.)
    he,wi = np.ceil((path.max(axis=0)[:2]-west+100.)*.5).astype(int)
    occupied = np.zeros((he,wi),np.uint8)
    def pixel(points):
        return np.rint((np.asarray(points)-west)*.5).astype(np.int32)[...,::-1].copy()
    def block(x,y,l,w,a):
        u,v = np.array([np.cos(a),np.sin(a)])*(l*.5+1.),np.array([-np.sin(a),np.cos(a)])*(w*.5+1.)
        q = np.array([x,y])
        cv2.fillPoly(occupied,[pixel([q-u-v,q+u-v,q+u+v,q-u+v])],1)
    for tags,points in data[2]:
        if tags.get('tunnel')!='yes':
            cv2.polylines(occupied,[pixel(points)],False,1,3)
    for tags,bounds in data[1]:
        block(*bounds)
    for kind,points,inner,name in data[0]:
        if kind in (7,11) and not inner:
            cv2.fillPoly(occupied,[pixel(points)],1)
    cv2.polylines(occupied,[pixel(path[:,:2])],True,1,6)
    for row in rows[1:]:
        k,x,y,_=row.split(',',3)
        if k not in ('0','19','3'):
            cv2.circle(occupied,tuple(pixel([float(x),float(y)])),2,1,-1)
    for i in range(11100,16390,6):
        d = path[i+1,:2]-path[i-1,:2]
        normal = np.array([-d[1],d[0]])/np.linalg.norm(d)
        for side in (-1,1):
            if side < 0 and any(abs(i*2-s)<94 for s in (22530,23108,24298,26394)):continue
            wooded = i*2<26800 or 27350<i*2<28000
            if random.random() > (.77 if wooded else .39):continue
            off = side*random.uniform(8.2,22.)
            x,y = path[i,:2]+normal*off
            c,r = pixel([x,y])
            if occupied[r,c] or sampler(x,y)<1.:continue
            fir = int(wooded and side>0 and random.random()<.61)
            size = random.uniform(7.,16.) if fir or side>0 else random.uniform(3.,10.)
            z = path[i,2]-.36+max(0.,abs(off)-9.)/17.*(sampler(x,y)-path[i,2]+.12)
            if abs(z-path[i,2])>5.:continue
            rows.append(f'{2-fir},{x:.3f},{y:.3f},{z-.17:.3f},{random.random()*6.:.3f},{size:.3f},{size*.2:.3f},{random.randrange(30000)},-')
            cv2.circle(occupied,(c,r),2,1,-1)


def main(src):
    cv2.setNumThreads(2)
    raw = read_map(src)
    if '--osm-only' in sys.argv:return
    data = scene.prepare(*raw)
    del raw
    sampler = terrain(src,data[0])
    path = np.loadtxt(src/'dawn-patrol.csv',delimiter=',')
    clearings = []
    # Open narrow sightlines toward the fjord on the descent and past the baths.
    for s in (20160,20832,21720,22530,23108,24298,26394):
        x,y = path[s//2,:2]
        clearings.append((x,y,x-15.,y-345.,36.))
    plates = [(s,label,False) for s,label in PLATES]+[(1570,'GAMLEBYEN',True),(230,'DILDONISSEN',True)]
    scene.generate(src,src,'dawn-patrol',sampler,data,waymarks=plates,clearings=clearings)
    clear(src,path,data,sampler)


if __name__=='__main__':
    main(Path(sys.argv[1]))
