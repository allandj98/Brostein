"""Offline Enebakk scenery, metre frame shared with all other DRIV Oslo routes."""
import sys
from pathlib import Path
from math import sin,cos,pi,atan2
from random import Random
from collections import Counter
import csv
import numpy as np
import cv2
from course import ROOT,OUTPUT,CACHE,scene,blur

BOUNDS=(10.784,59.751,11.104,59.985)
VILLAGES=[(1350,'BOGERUD'),(2430,'BØLER'),(3340,'ULSRUD'),(5170,'HELLERUD'),
          (8080,'LINDEBERG'),(10390,'FURUSET'),(12810,'LØRENSKOG'),
          (20580,'VOLLA'),(22170,'RÆLINGEN'),(36800,'FLATEBY'),
          (46620,'ENEBAKK'),(55780,'YTRE ENEBAKK'),(61160,'DURUD'),
          (66480,'KROKHOL'),(73640,'KLEMETSRUD'),(77910,'HAUKETO'),
          (79040,'LJABRU'),(79880,'SÆTER'),(81840,'SKULLERUD')]

def loadmap(osm):
    import json
    # Only the local XML extract and public cartographic tags are read.
    # No map account, edit records, rider identities or times are retained.
    src=scene.parse(osm,BOUNDS)
    return scene.prepare(*src)

def bake(data,dtm,geo):
    cv2.setNumThreads(2)
    p=np.loadtxt(OUTPUT/'enebakk.csv',delimiter=',')
    m=2*np.arange(len(p))
    theta=np.arctan2(*np.gradient(p[:,:2],axis=0).T[::-1])
    side=np.stack((-np.sin(theta),np.cos(theta)),1)
    urban=(m<20700)|((m>36100)&(m<39200))|((m>45800)&(m<47100))|((m>54800)&(m<58850))|(m>74800)
    width=np.where(urban,3.52,3.31)
    flags=np.where(urban,46,13).astype(int)
    angle=np.abs(np.gradient(np.unwrap(theta)))
    flags[angle>.057]=256
    # 6m lookup for the full corridor, avoiding a multi-gigabyte 2m image.
    pitch=6.
    origin=p[:,:2].min(0)-2400.
    shape=np.ceil((p[:,:2].max(0)+2400.-origin)/pitch).astype(int)
    def grid(q):
        return np.rint((np.asarray(q)-origin)/pitch).astype(np.int32)
    def pixel(q):return grid(q)[:,::-1].copy()
    cover=np.zeros(shape,'uint8')
    mask=np.ones(shape,'uint8')
    key=tuple(grid(p[:,:2]).T)
    mask[key]=0
    distance,labels=cv2.distanceTransformWithLabels(mask,cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
    distance*=pitch
    stations=np.zeros(labels.max()+1,'int32')
    stations[labels[key]]=np.arange(len(p))
    station=stations[labels]
    del labels,stations,mask
    def nearest(q):
        ii=station[tuple(grid(q).T)]
        # Refine the nearest point on the road in metres, not raster cells.
        delta=q-p[ii,:2]
        move=np.rint((delta[...,0]*side[ii,1]-delta[...,1]*side[ii,0])*.5).astype(int)
        return np.clip(ii+move,0,len(p)-1)
    # The BBBike extract ends before the eastern shore. Measure the
    # contiguous low-relief cells of the lake directly in the DTM. Exclude
    # isolated fields, terraces and other flat features at similar heights.
    kernel=np.ones((3,3),'uint8')
    near_lake=(np.abs(dtm-106.)<1.8) & ((cv2.dilate(dtm,kernel)-cv2.erode(dtm,kernel))<.57)
    _,lake_regions,areas,_=cv2.connectedComponentsWithStats(near_lake.astype('uint8'))
    large=areas[:,4]>2000
    large[0]=False
    oeyeren=cv2.morphologyEx(large[lake_regions].astype('uint8'),cv2.MORPH_CLOSE,kernel,iterations=2)
    oeyeren=cv2.dilate(oeyeren,kernel,iterations=1).astype(bool) & (abs(dtm-106.)<1.95)
    dtm[oeyeren]=106.
    def lake(q):
        x,y=q.T
        e,n=scene.E0+x*scene.S+y*scene.C,scene.N0+x*scene.C-y*scene.S
        west,north,step=geo
        u=np.clip((e-west)/step,0.,dtm.shape[1]-1).astype(int)
        v=np.clip((north-n)/step,0.,dtm.shape[0]-1).astype(int)
        return oeyeren[v,u]
    def heights(q,i):
        x,y=q[...,0],q[...,1]
        e,n=scene.E0+x*scene.S+y*scene.C,scene.N0+x*scene.C-y*scene.S
        west,north,step=geo
        u=np.clip((e-west)/step-.5,0.,dtm.shape[1]-1.001)
        v=np.clip((north-n)/step-.5,0.,dtm.shape[0]-1.001)
        r,c=v.astype(int),u.astype(int)
        a,b=v-r,u-c
        return (1-a)*(dtm[r,c]*(1-b)+dtm[r,c+1]*b)+a*(dtm[r+1,c]*(1-b)+dtm[r+1,c+1]*b)
    def ground(q):
        idx=nearest(q)
        d=np.linalg.norm(q-p[idx,:2],axis=-1)
        h=p[idx,2]; real=heights(q,idx)
        # Near the road enforce smooth drainage. Limit the slopes of cut
        # banks before meeting the actual DEM beyond the road reserve.
        dh=np.clip(real-h,-.50*d,.49*d)
        a=np.clip((d-8.)/24.,0.,1.)
        return h-.41+a*(dh+.16)-np.clip((9.-d)*.18,0.,1.6)
    features,buildings,roads,nodes,_,_=data
    for code in (9,1,2,8,11,7):
        for k,poly,inner,_name in features:
            if k==code:cv2.fillPoly(cover,[pixel(poly)],1 if inner else (9 if k==11 else k))
    def land(q):
        keys=tuple(grid(q).T)
        value=cover[keys].copy()
        i=station[keys];s=m[i]
        # Beyond the Oslo extract use the rolling agricultural and forest
        # belts. Keep the large water bodies at the measured water level.
        base=np.where(urban[i],8,np.where(((s>21000)&(s<60000))&
                (np.cos(q[:,0]*.013)+np.sin(q[:,1]*.018)>-.53),3,1))
        value=np.where(value==0,base,value)
        value=np.where((value==2)|(value==3),3+((np.sin(.015*q[:,0])+.7*np.cos(.008*q[:,1]))>0),value)
        return value
    for sign,bit in [(-1,64),(1,128)]:
        woods=land(p[:,:2]+side*sign*25.)==1
        flags[woods]|=bit
    slopes=[]
    for sign in [-1,1]:
        q=p[:,:2]+14.*sign*side
        slopes.append(np.clip(blur(heights(q,np.arange(len(p)))-p[:,2],5.),-1.95,1.95))
    rows=[f'{m[-1]},0,0,0,0,0']
    for i in range(len(p)):
        rows.append(f'0,{int(i==0)},{i},{width[i]:.3f},{flags[i]},{slopes[0][i]:.3f},{slopes[1][i]:.3f}')
    print('road',len(rows),flush=True)
    # Binary subdivisions of 128 m squares. Force each hanging vertex to
    # the midpoint of its coarser neighbour to avoid holes on steep grades.
    lo=np.ceil((origin+160.)/128.)*128.
    hi=np.floor((origin+shape*pitch-160.)/128.)*128.
    cells=np.stack(np.meshgrid(*[np.arange(a,b,128.) for a,b in zip(lo,hi)]),axis=-1).reshape(-1,2)
    groups=[]
    for size,radius in [(128,900),(64,347),(32,105),(16,29),(8,0)]:
        dist=distance[tuple(grid(cells+size*.5).T)]
        split=dist<radius
        chosen=cells[(~split)&(dist<1800.)]
        groups.append((size,chosen))
        cells=(cells[split,None,:]+np.array([[0,0],[1,0],[0,1],[1,1]])*(size*.5)).reshape(-1,2)
    known={}
    surface={}
    for size,q in groups:
        corners=(q[:,None,:]+np.array([[0,0],[1,0],[1,1],[0,1]])*size)
        coords=corners.reshape(-1,2)
        h=ground(coords).reshape(-1,4)
        centres=q+size*.5
        kinds=land(centres)
        extent=distance[tuple(grid(centres).T)]
        kinds[lake(centres) & (np.ptp(h,axis=1)<3.4) & (extent>42.)]=7
        kinds[(kinds==7)&(extent<12.)]=8
        for c,z,k in zip(corners,h,kinds):
            xx,yy=int(c[0,0]),int(c[0,1])
            a,b,d,e=z
            a=known.get((xx,yy),a);b=known.get((xx+size,yy),b)
            d=known.get((xx+size,yy+size),d);e=known.get((xx,yy+size),e)
            surface[xx,yy,size]=(a,b,d,e,int(k))
            if size>8:
                half=size//2
                known[xx+half,yy]=.5*(a+b);known[xx+size,yy+half]=.5*(b+d)
                known[xx+half,yy+size]=.5*(d+e);known[xx,yy+half]=.5*(e+a)
            rows.append(f'19,{xx},{yy},{a:.3f},{size},{b:.3f},{d:.3f},{e:.3f},{k}')
    print('terrain',len(rows),flush=True)

    rng=np.random.default_rng(510126)
    occupied=np.zeros_like(cover)
    def append(k,x,y,z,a=0.,h=0.,w=0.,seed=0.,label='-'):
        rows.append(f'{k},{x:.3f},{y:.3f},{z:.3f},{a:.4f},{h:.3f},{w:.3f},{seed:.3f},{label}')
    def xy(i,d):
        return p[i,:2]+side[i]*np.asarray(d)[...,None]
    def verge(i,d):
        k=np.clip((abs(d)-width[i]-.47)/(14.-width[i]-.47),0.,1.)
        return p[i,2]-.072+k*slopes[int(d>0)][i]
    for s,label in VILLAGES:
        i=min(s//2,len(p)-1)
        d=5.85 if urban[i] else 4.75
        append(24,*xy(i,d),verge(i,d)-.12,theta[i],0.,2.42,0.,label)
    for i in range(33,len(p)-40,21):
        if not urban[i] or flags[i]&256:continue
        d=4.89*(-1 if (i//21)%2 else 1)
        append(15,*xy(i,d),p[i,2]-.04,theta[i]-np.sign(d)*pi*.5)
    for i in range(351,len(p)-200,391):
        if urban[i] and not flags[i]&256:
            append(17,*xy(i,-6.83),verge(i,-6.83),theta[i])
    # Mapped Oslo buildings ranked by proximity to the road. Avoid filling
    # large slopes with proxies or placing facades in the road at bends.
    shapes=np.array([footprint for t,footprint in buildings])
    q=shapes[:,:2]
    cells=grid(q)
    valid=np.all((cells>5)&(cells<shape-5),axis=1)
    candidates=np.where(valid & (shapes[:,2]<75.) & (shapes[:,3]>3.) & (shapes[:,2]*shapes[:,3]>49.))[0]
    q=q[candidates]
    i=nearest(q)
    g=np.linalg.norm(q-p[i,:2],axis=1)
    # Keep both the race village and final approach clear, while still
    # modelling the actual apartments and offices in the second row.
    race=(m[i]<170)|(m[i]>m[-1]-330)
    good=(g>np.where(race,38.,10.)) & (g<159.)
    edge=((m[i]<1500)|(m[i]>m[-1]-1500))[good]
    centre=m[i][good]
    scale=np.maximum(0.,np.log(np.prod(shapes[candidates[good],2:4],axis=1)/105.))
    candidates=candidates[good];g=g[good]
    def home(k,centre,l,w,a,h):
        u,v=grid(centre)
        if occupied[u,v]:return False
        x=np.array([cos(a),sin(a)])*l*.5
        y=np.array([-sin(a),cos(a)])*w*.5
        corners=(centre+np.array([-x-y,x-y,x+y,-x+y]))
        test=np.vstack((corners,centre,centre+x,centre-x,centre+y,centre-y))
        idx=nearest(test)
        gaps=np.linalg.norm(test-p[idx,:2],axis=1)
        if np.min(gaps)<10. or np.any(((m[idx]<170)|(m[idx]>m[-1]-330)) & (gaps<21.)):return False
        if np.any(land(test)==7) or lake(test).any():return False
        levels=ground(test)
        if np.ptp(levels)>min(6.,h*.84):return False
        z=np.median(levels)-.07
        append(k,*centre,z,a,l,w,h)
        cv2.fillPoly(occupied,[pixel(corners)],1)
        return True
    total=0
    # Pick the nearest mapped facade per 80 m before filling in the
    # rest. This avoids spending the whole mesh budget on dense suburbs.
    rank=g+rng.uniform(0.,12.,len(g))-12.*scale-32.*edge
    ranked=np.argsort(rank)
    _,first=np.unique(centre[ranked]//80,return_index=True)
    order=np.r_[ranked[first],np.delete(ranked,first)]
    for j in candidates[order]:
        tags,(x,y,l,w,a)=buildings[j]
        kind=tags.get('building')
        small=kind in ('shed','garage','hut','garages') or l*w<60.
        block=kind in ('apartments','office','school','commercial','retail') or l*w>399.
        barn=kind in ('barn','stable','farm_auxiliary','cowshed')
        k=5 if barn else 7 if small else 6 if block else 4
        h={4:5.42,5:6.91,6:12.43,7:2.8}[k]+rng.uniform(-.22,.54)
        if k==6 and tags.get('building:levels','').isdigit():h=np.clip(3.05*int(tags['building:levels']),6.,26.)
        total+=int(home(k,np.array([x,y]),.93*l,.93*w,a,h))
        if total>=926:break
    print('houses',total,flush=True)
    # Verges, field boundaries and reflectors follow the actual camber.
    for i in range(10920,min(36600,len(p)-55),98):
        if urban[i] or np.max(angle[i:i+55])>.016:continue
        sign=rng.choice([-1,1])
        if 22800<m[i]<57500:
            kind=14;off=7.8
        elif 59800<m[i]<72800 and rng.random()<.6:
            kind=18;off=4.27
        else:continue
        for j in range(i,i+48,2):
            a,b=xy(j,sign*off),xy(j+2,sign*off)
            z0,z1=verge(j,sign*off),verge(j+2,sign*off)
            append(kind,*a,z0,atan2(*((b-a)[::-1])),np.linalg.norm(b-a),z1-z0,0.)
    # Woodland belts follow mapped land cover or the eastern rural pattern.
    # Three-plane groves farther back preserve the simulation frame budget.
    for close,count in [(True,11300),(False,48000)]:
        i=rng.integers(45,len(p)-123,count)
        d=(rng.uniform(8.,21.,count) if close else 19.+rng.exponential(131.,count))*rng.choice([-1.,1.],count)
        q=xy(i,d)
        cells=tuple(grid(q).T)
        ok=(occupied[cells]==0)
        actual=np.linalg.norm(q-p[nearest(q),:2],axis=1)
        ok&=(actual>=(8. if close else 16.)) & (actual<726.)
        typ=land(q)
        chance=rng.random(count)
        ok&=(typ==1) | ((typ==8)&(chance<.29)) | ((typ==9)&(chance<.18)) | (((typ==3)|(typ==4))&(chance<.053))
        ok&=~(((m[i]>22000)&(m[i]<40300))&(d<0.)&(chance<.61))
        ok&=~(((m[i]>53000)&(m[i]<61200))&(chance<.45))
        for mark in (24520,30480,34590,43280,50310,53912,27800,48400):
            ok&=~((np.abs(m[i]-mark)<150)&(np.abs(d)<32.))
        ids=np.flatnonzero(ok)
        floor=ground(q[ids])
        n=0
        for j,z in zip(ids,floor):
            r,c=cells[0][j],cells[1][j]
            if occupied[r,c]:continue
            k=i[j]
            if close:
                grade=verge(k,d[j])
                if abs(d[j])<11.5:z=grade
                else:z=min(grade,z)
                kind=1 if typ[j]==1 and rng.random()<.63 else 2
                size=rng.uniform(8.2,17.9) if typ[j]==1 else rng.uniform(6.3,12.4)
                radius=size*rng.uniform(.158,.216)
            else:
                if z<108. and 21300<m[k]<47200:continue
                size=rng.uniform(11.5,23.)
                radius=size*rng.uniform(.31,.47)
                kind=3
            append(kind,*q[j],z-(.24 if close else .72),rng.random()*6.28,size,radius,int(rng.integers(32000)))
            occupied[r,c]=1
            n+=1
            if n>=(2940 if close else 18500):break
        print('trees',close,n,flush=True)
    # Light-weight groves along the edges of the open agricultural belt
    # and behind the Skullerud race village. Respect the sightline down
    # the course, lakes, actual building footprints and event positions.
    seeds=np.r_[np.arange(0,900,13),np.arange(len(p)-900,len(p),13),
                np.arange(880,10800,47),np.arange(19300,28800,23)]
    anchors=np.repeat(seeds,9)
    i=(anchors+rng.integers(-20,21,len(anchors))).clip(0,len(p)-1)
    d=np.repeat(rng.choice([-1.,1.],len(seeds))*rng.uniform(31.,193.,len(seeds)),9)
    q=xy(i,d)+rng.normal(0.,14.,(len(i),2))
    j=nearest(q)
    gap=np.linalg.norm(q-p[j,:2],axis=1)
    ok=(gap>np.where((m[j]<260)|(m[j]>m[-1]-460),30.,19.)) & (land(q)!=7) & ~lake(q)
    ok&=(occupied[tuple(grid(q).T)]==0)
    for a,z in zip(q[ok],ground(q[ok])):
        u,v=grid(a)
        if occupied[u-1:u+2,v-1:v+2].any():continue
        size=rng.uniform(10.6,19.8)
        append(3,*a,z-.63,rng.random()*6.28,size,size*rng.uniform(.33,.45),int(rng.integers(32000)))
        occupied[u,v]=1
    # Pin tree roots to the very same triangles the renderer uses. A
    # coarser forest tile may differ from the source DTM near steep cuts.
    # Keep feed and spectator areas clear of foliage, fences and railings.
    decorated=[]
    group=[]
    for line in rows:
        if line.split(',',1)[0] not in ('1','2','3','14','18'):
            decorated.append(line)
        else:group.append(line.split(','))
    coords=np.array([[float(v) for v in r[1:3]] for r in group])
    candidates=nearest(coords)
    inland=~lake(coords)
    for r,q,j,not_lake in zip(group,coords,candidates,inland):
        s=2*j
        if r[0] in ('14','18'):
            if any(abs(s-mark)<20 for mark in (35070,50310,63484)):continue
        else:
            if not not_lake:continue
            gap=np.linalg.norm(q-p[j,:2])
            if gap<38. and any(abs(s-mark)<30 for mark in (24412,30744,35070,43304,50310,54152,28280,48412)):continue
            x,y=q
            for size in (8,16,32,64,128):
                x0,y0=int(x//size)*size,int(y//size)*size
                tile=surface.get((x0,y0,size))
                if tile:
                    a,b,d,e,kind=tile
                    if kind==7:break
                    u,v=(x-x0)/size,(y-y0)/size
                    z=a+u*(b-a)+v*(d-b) if u>v else a+v*(e-a)+u*(d-e)
                    if gap>=11.5:r[3]=f'{z-(.63 if r[0]=="3" else .21):.3f}'
                    break
            if not tile or tile[-1]==7:continue
        decorated.append(','.join(r))
    from east import apply
    rows=apply(decorated)
    assert len(rows)<350000,len(rows)
    (OUTPUT/'enebakk-scene.csv').write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
    print('done',len(rows),Counter(x.split(',',1)[0] for x in rows[1:]))

def dem(file):
    raster=cv2.imread(str(file),-1)
    assert raster.shape==(1700,1450) and np.isfinite(raster).all()
    # GPX uses barometric elevations. Align the DTM vertically by the
    # median difference measured on the GPX, retaining the true relief.
    return raster.astype(float)+4.8

if __name__=='__main__':
    bake(loadmap(sys.argv[1]),dem(sys.argv[2]),(262000.,6656000.,20.))
