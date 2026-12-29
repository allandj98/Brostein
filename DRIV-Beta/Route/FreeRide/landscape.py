"""Merge the six local map layers into one terrain and one set of road strips.
Uses only the shared game data and the baked links, no external services.
"""
from collections import Counter
from math import floor,hypot,cos,sin
import cv2
import numpy as np
from network import DATA,network,offsets

def bake():
    cv2.setNumThreads(2)
    nodes,edges=network()
    start,order=offsets(edges)
    p=np.vstack([edges[i][-1] for i in order])
    origin=np.floor(p[:,:2].min(0)/64).astype(int)*64-640
    limit=np.ceil(p[:,:2].max(0)/64).astype(int)*64+640
    size=tuple((limit-origin)//4+1)
    pix=np.rint((p[:,:2]-origin)/4).astype(int)
    road=np.ones(size,np.uint8)
    road[pix[:,0],pix[:,1]]=0
    d,labels=cv2.distanceTransformWithLabels(road,cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
    d*=4.
    ls=np.zeros(labels.max()+1,dtype=np.int32)
    ls[labels[pix[:,0],pix[:,1]]]=np.arange(len(p))
    ids=ls[labels]
    del labels,road,ls
    x0,y0=map(int,origin)
    def cell(x,y):return round((x-x0)*.25),round((y-y0)*.25)
    # Each shared tile is selected once, preferring the most detailed source.
    ground={}
    extras=[]
    rowdata={}
    for name in ('sorkedalen','grefsen','ring3','maridalen','ekeberg','dawn-patrol'):
        by_id={}
        rowdata[name]=by_id
        with (DATA/(name+'-scene.csv')).open(encoding='utf8')as f:
            next(f)
            for line in f:
                v=line.rstrip().split(',')
                k=int(v[0])
                if k==0:
                    by_id[int(v[2])]=v[3:]
                    continue
                if k==19:
                    x,y=int(v[1]),int(v[2])
                    i,j=cell(x,y)
                    if not(0<=i<size[0] and 0<=j<size[1]) or d[i,j]>600:continue
                    n=int(v[4])
                    ground[x,y,n]=(float(v[3]),float(v[5]),float(v[6]),float(v[7]),int(v[8]))
                else:
                    extras.append((name,k,line.rstrip(),v))
    # Road rows and marking flags remain in original metre coordinates.
    rows=[f'{2*(len(p)-1)},0,0,0,0,0']
    flags=np.zeros(len(p),int)
    for edge in order:
        a,b,tag,source,off,pts=edges[edge]
        data=rowdata.get(source,{})
        for j,v in enumerate(pts):
            k=start[edge]+j
            w,f,l,r=data.get(off//2+j,('3.20','33' if tag=='urban' else '16','0','0'))
            f=int(f)
            if source=='grefsen':f&=~1024
            if source=='grefsen' and j<120:f&=~2048
            if source=='ring3' and edge==19:f&=~3072
            if j<6 or j>=len(pts)-6:
                if not (f&3072):f=256
            if edge==28 and j>2350:f=256
            flags[k]=f
            rows.append(f'0,{int(j==0)},{k},{w},{f},{l},{r}')
    print('road vertices',len(p),'source tiles',len(ground),flush=True)
    x,y,z=p.T
    # Deduplicate near props between adjoining route exports. Exclude the
    # highest-cost distant stands and retain the original surveyed landmarks.
    seen=set()
    counts=Counter()
    for src,k,line,v in extras:
        a,b,h,ang,s,w,l=map(float,v[1:8])
        i,j=cell(a,b)
        if not(0<=i<size[0] and 0<=j<size[1]):continue
        station=ids[i,j]
        gap=hypot(a-x[station],b-y[station])
        if k!=30 and gap>165:continue
        if k==3:
            if gap<29. or gap>148. or int(l)%3!=0:continue
        if k in (1,2) and (gap<6.4 or int(l)%5==0 or gap>31):continue
        if k in (4,5,6,7):
            if gap>71. or (gap>32. and k==7) or (k==7 and s*w<28):continue
            u,v0=a-x[station],b-y[station]
            if abs(cos(ang)*u+sin(ang)*v0)<.5*s+4.5 and abs(-sin(ang)*u+cos(ang)*v0)<.5*w+4.5:continue
        if k in (9,10,11,12,13,14,15,16,17,18,22,23,24):
            if gap>30 or gap<(2.52 if k==16 else 3.85):continue
            if k==16 and np.min(np.linalg.norm(nodes[:,:2]-[a,b],axis=1))<18:continue
            if k==9 and station%4!=0:continue
        if src=='ekeberg' and -7100<a<-5630 and 4650<b<5400:continue
        if k==8:continue
        if src=='grefsen' and k==15 and station<5800:continue
        key=(k,round(a),round(b)) if k!=3 else (k,round(a/11),round(b/11))
        if key in seen:continue
        seen.add(key)
        rows.append(line)
        counts[k]+=1
    print('props',len(rows)-len(p)-1,counts,flush=True)
    # Native 60 m horizon is also available where no individual route reached.
    blob=np.fromfile(DATA/'oslo-horizon.bin',dtype='<u2',count=696*546,offset=16).reshape(546,696)
    dem=(blob&8191)*.1
    def sample(a,b):
        for n in (4,8,16,32,64):
            u,v=a//n*n,b//n*n
            tile=ground.get((u,v,n))
            if tile is not None:
                q,r,t,h,k=tile
                t1,t2=(a-u)/n,(b-v)/n
                return (1-t1)*((1-t2)*q+t2*h)+t1*((1-t2)*r+t2*t),k
        u,v=(a+29400)/60,(b+14400)/60
        i,j=floor(u),floor(v)
        u-=i;v-=j
        alt=(1-u)*((1-v)*dem[j,i]+v*dem[j+1,i])+u*((1-v)*dem[j,i+1]+v*dem[j+1,i+1])
        return alt,[7,1,9,2,7][min(4,int(blob[j,i]>>13))]
    # Adaptive terrain patches. Preserve the most detail immediately below
    # roads and seams. Lower the terrain around both mouths of the Ring 3.
    leaves=[]
    def visit(a,b,n):
        mid=n//2
        i,j=cell(a+mid,b+mid)
        g=d[i,j]
        if g>440.:return
        if (n==64 and g<154.) or (n==32 and g<55.) or (n==16 and g<22.) or (n==8 and g<7.5):
            for x1 in (a,a+mid):
                for y1 in (b,b+mid):visit(x1,y1,mid)
        else:
            k=sample(a+mid,b+mid)[1]
            if k==7 and g<12.:k=0
            leaves.append((a,b,n,k))
    for a in range(x0,int(limit[0]),64):
        for b in range(y0,int(limit[1]),64):visit(a,b,64)
    print('tiles',Counter(w for _,_,w,_ in leaves),flush=True)
    def height(a,b):
        i,j=cell(a,b)
        k=ids[i,j]
        gap=hypot(x[k]-a,y[k]-b)
        cut=20. if flags[k]&3072 else 10.
        q=z[k]-(1.15 if flags[k]&3072 else .61)
        if gap<cut:return round(q,2)
        h=sample(a,b)[0]
        weight=min(1.,(gap-cut)/18.)
        return round(float(q+(h-q)*weight),2)
    heights={}
    for a,b,n,k in sorted(leaves,key=lambda r:-r[2]):
        corners=[(a,b),(a+n,b),(a+n,b+n),(a,b+n)]
        for pt in corners:
            if pt not in heights:heights[pt]=height(*pt)
        if n==4:continue
        for c1,c2 in zip(corners,corners[1:]+corners[:1]):
            mid=((c1[0]+c2[0])//2,(c1[1]+c2[1])//2)
            if mid not in heights:heights[mid]=round(.5*(heights[c1]+heights[c2]),2)
    for a,b,n,k in leaves:
        rows.append(f'19,{a},{b},{heights[a,b]},{n},{heights[a+n,b]},{heights[a+n,b+n]},{heights[a,b+n]},{k}')
    from streets import decorate
    decorate(rows, edges)
    print('rows',len(rows))
    (DATA/'oslo-free-scene.csv').write_text('\n'.join(rows)+'\n',encoding='utf8')
if __name__=='__main__':bake()
