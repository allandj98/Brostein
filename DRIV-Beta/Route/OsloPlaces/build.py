"""Map real points of interest and residential footprints to DRIV's metric Oslo grid."""
import sys, json, math, re, csv
from collections import defaultdict, Counter
from pathlib import Path
import numpy as np
import cv2
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'Maridalen'))
import scene
DATA=HERE.parents[1]/'Content'/'DrivData'
routes=['enebakk','dawn-patrol','maridalen','sorkedalen','ring3','grefsen','ekeberg','tryvann','kongsveien']

def grid(x,y):
    return math.floor(x/100),math.floor(y/100)

def course(name):
    if name=='kongsveien':
        path=DATA.parents[2]/'DRIV-Kongsveien'/'Content'/'DrivData'/'kongsveien.csv'
        return np.loadtxt(path,delimiter=',',usecols=(0,1,2))+[-4971.665,4259.7872,0]
    r=np.loadtxt(DATA/(name+'.csv'),delimiter=',')
    if name=='tryvann':r[:,2]+=139.5
    return r

tracks={name:course(name) for name in routes}
network=defaultdict(list)
for name,r in tracks.items():
    for i in range(0,len(r),3):
        x,y=r[i,:2]; a,b=grid(x,y)
        for u in range(a-1,a+2):
            for v in range(b-1,b+2):
                network[(u,v)].append((name,i))

def candidates(x,y):
    rows=network.get(grid(x,y),[])
    if not rows:return []
    close={}
    for key,i in rows:
        p=tracks[key][i]
        d=(p[0]-x)**2+(p[1]-y)**2
        if d<=100**2 and (key not in close or d<close[key][0]):close[key]=(d,i)
    return sorted((math.sqrt(d),key,i) for key,(d,i) in close.items())

def kind(tags):
    a=tags.get('amenity','');s=tags.get('shop','')
    if tags.get('disused')=='yes':return ''
    name=(tags.get('name') or tags.get('brand') or '').strip()
    if a=='fuel':
        return tags.get('brand') or name or 'BENSIN'
    if name.startswith('Ljabruskolen'):name='Ljabruskolen'
    if name in ('A-blokka','C-blokka','Ekebergparken'):return ''
    if len(name)>43:
        name=re.split(r' - | / | – |, ',name)[0]
        if len(name)>43:name=name[:43].rsplit(' ',1)[0]
    if a in ('dentist','doctors') and not any(w in name.lower() for w in ('tann','lege','klinikk','helse','senter','hospital','medisin')):return ''
    if not name:return ''
    if s:
        brand=(tags.get('brand','')+' '+name).lower()
        if 'kiwi' in brand:return 'KIWI'
        if 'rema 1000' in brand or 'rema1000' in brand:return 'REMA 1000'
        if s not in ('vacant','no','yes','outpost','mall'):return 'ST:'+name
    if a in ('school','college','university') or tags.get('building')=='school':return 'SK:'+name
    if a in ('community_centre','hospital','kindergarten','nursing_home','townhall','library','police',
             'fire_station','arts_centre','clinic','cinema','theatre','post_office','pharmacy','doctors','dentist') or \
       tags.get('leisure') in ('sports_centre','fitness_centre','stadium','ice_rink') or \
       tags.get('tourism') in ('hotel','hostel','museum') or tags.get('railway')=='station':return 'SV:'+name
    if a in ('restaurant','cafe','fast_food','pub','bank'):return 'ST:'+name
    return ''

def features(files):
    for path in files:
        with open(path, encoding='utf8') as f:
            for line in f:yield json.loads(line)

def read(files):
    blocks=defaultdict(list)
    places=[]
    for tags,shape in features(files):
        if not shape:continue
        label=kind(tags)
        if not label and 'building' not in tags:continue
        mid=scene.loc(shape[0])
        if grid(*mid) not in network:continue
        if len(shape)>=3:
            points=[scene.loc(p) for p in shape]
            x,y,l,w,a=scene.rectangle(points)
        else:
            x,y=mid; l=w=a=0
        if not math.isfinite(x+y) or grid(x,y) not in network:continue
        if 'building' in tags and 4<w<=130 and 6<l<=190 and tags['building'] not in ('roof','construction','ruins','no'):
            h=float(tags['height']) if re.fullmatch(r'\d+(\.\d+)?',tags.get('height','')) else \
               (3.1*float(tags['building:levels']) if tags.get('building:levels','').isdigit() else 0)
            blocks[grid(x,y)].append((x,y,l,w,a,h,tags['building']))
        if label:
            label=' '.join(label.replace(',',' ').replace(';',' ').split())[:48]
            rank=0 if label in ('KIWI','REMA 1000') or tags.get('amenity')=='fuel' else 1 if label.startswith('SK:') else 2 if label.startswith('SV:') or tags.get('shop') in ('supermarket','convenience') else 3
            places.append((rank,x,y,l,w,a,label))
    return places,blocks

def seat(plots,audit):
    # Place the foundation on the same two triangles rendered by Unreal.
    # A point can occur in two scenes. Prioritize the route used for the
    # facade orientation, then the first matching 2 m road corridor.
    lookup=defaultdict(list)
    levels={}
    for i,(x,y,*_) in enumerate(plots):
        for u in range(-2,1):
            for v in range(-2,1):
                a,b=grid(x,y);lookup[a+u,b+v].append(i)
    for key in routes:
        scene_file=DATA/(key+'-scene.csv')
        if not scene_file.exists():continue
        with scene_file.open(encoding='utf8') as fp:
            for line in fp:
                if not line.startswith('19,'):continue
                row=line.strip().split(',')
                if row[-1]=='7':continue
                x,y,z,r,b,c,d=map(float,row[1:8])
                for i in lookup.get(grid(x,y),()):
                    xx,yy,*_=plots[i]
                    if not (x<=xx<x+r and y<=yy<y+r):continue
                    X=(xx-x)/r;Y=(yy-y)/r
                    height=z+X*(b-z)+Y*(c-b) if X>=Y else z+X*(c-d)+Y*(d-z)
                    rank=(0 if key==audit[i][0] else 1,r)
                    if i not in levels or levels[i][0]>rank:levels[i]=(rank,height)
    for i,(_,h) in levels.items():
        x,y,z,*tail=plots[i]
        # Do not raise a road-facing site above the verge on steep banks.
        D=audit[i][2]
        if abs(z-h)>max(4,.4*D):continue
        plots[i]=(x,y,h+.24,*tail)

def main(files):
    places,blocks=read(files)
    print(len(places),'POIs,',sum(map(len,blocks.values())),'buildings',flush=True)
    chosen=[]; audit=[]
    for rank,x,y,l,w,a,label in sorted(places):
        paths=candidates(x,y)
        if not paths:continue
        d,route,i=paths[0]
        if d>[92,94,68,42][rank] or d<9.5:continue
        # Use the actual enclosing structure for a shop mapped as a node,
        # and the closest suitable school building for an entire campus.
        found=[]
        g1,g2=grid(x,y)
        for u in range(g1-1,g1+2):
            for v in range(g2-1,g2+2):
                for block in blocks.get((u,v),[]):
                    bx,by,L,W,az,_,typ=block
                    if typ in ('garage','garages','shed','hut') or L*W<65:continue
                    if label.startswith('SK:') and typ not in ('yes','school','college','university'):continue
                    dx=(x-bx)*math.cos(az)+(y-by)*math.sin(az)
                    dy=(y-by)*math.cos(az)-(x-bx)*math.sin(az)
                    gap=math.hypot(max(0,abs(dx)-.5*L),max(0,abs(dy)-.5*W))
                    if gap>(min(23,l*.25) if rank==1 else 3.5):continue
                    score=gap+.15*math.hypot(x-bx,y-by)+(.0 if typ=='school' else 4. if rank==1 else 0.)
                    found.append((score,block))
        fuel=':' not in label and label not in ('KIWI','REMA 1000')
        H=0
        if found and not fuel:
            _,(bx,by,L,W,az,h,typ)=min(found)
            if math.hypot(bx-x,by-y)<(38 if rank==1 else 18):
                x,y,l,w,a,H=bx,by,L,W,az,h
        near=candidates(x,y)
        if not near:continue
        d,route,i=near[0]
        if d<9.5 or d>98:continue
        r=tracks[route]
        dx,dy=r[i,:2]-[x,y]
        towards=math.atan2(dy,dx)
        if w>4:
            # The frontage follows the footprint and faces the nearest road.
            turns=round((towards-a)/(math.pi/2))
            yaw=a+turns*math.pi/2
            front,depth=(l,w) if turns%2 else (w,l)
        else:
            yaw=towards
            front,depth=(26,20) if rank<=1 else (17,13)
        front=max(9,min(front,42 if rank==1 else 33 if rank==0 else 24))
        depth=max(9,min(depth,25 if rank<=1 else 17))
        if fuel:
            front=max(front,19); depth=max(depth,16)
        # Fit to all nearby roads, including the far side of a bend.
        cs,sn=math.cos(yaw),math.sin(yaw)
        for _,key,j in near:
            seg=tracks[key][max(0,j-65):j+66,:2]-[x,y]
            X=np.abs(seg[:,0]*cs+seg[:,1]*sn)
            Y=np.abs(-seg[:,0]*sn+seg[:,1]*cs)
            pad=8. if key=='ring3' else 5.9
            if not np.any((X<depth/2+pad)&(Y<front/2+pad)):continue
            if np.min(X[Y<front/2+pad])>=pad+(5 if fuel else 3.6):
                depth=min(depth,2*(np.min(X[Y<front/2+pad])-pad))
            else:
                front=min(front,2*(np.min(Y[X<depth/2+pad])-pad))
        if front<8 or depth<7 or (fuel and min(front,depth)<10):continue
        if any(math.hypot(x-u,y-v)<max((front+f)*.49,34 if label==s else 0) for u,v,z,t,f,b,h,s in chosen):continue
        z=r[i,2]-.08
        # Anchor on the same local ground as the surrounding buildings.
        if found and not fuel and math.hypot(bx-x,by-y)<3: z=r[i,2]-.17
        height=max(4.2,min(H or (9.5 if rank==1 else 6.6 if rank<=2 else 5.5),19.))
        chosen.append((x,y,z,yaw,front,depth,height,label))
        audit.append((route,2*i,round(d,1),label))
    # The eastern part of the race is outside the Oslo XML extract. Use
    # documented point locations, retaining their setback even across fields.
    r=tracks['enebakk']
    with (HERE/'enebakk-sites.csv').open(encoding='utf8') as f:
        for site in csv.DictReader(f):
            label=site['label']
            x,y=scene.loc((float(site['lon']),float(site['lat'])))
            v=r[:,:2]-[x,y]
            distances=np.linalg.norm(v,axis=1)
            i=int(distances.argmin())
            d=distances[i]
            assert 35290 < i*2 < 61884 and 16 < d < (260 if label.startswith(('SK:','SV:')) else 98)
            yaw=math.atan2(v[i,1],v[i,0])
            if label.startswith('SK:'):front,depth,h=40,22,9.5
            elif label in ('Esso','Uno-X'):front,depth,h=27,20,5.7
            elif label in ('KIWI','REMA 1000'):front,depth,h=33,24,6.7
            elif 'hall' in label:front,depth,h=31,18,10.4
            else:front,depth,h=22,15,6.8
            assert all(math.hypot(x-u,y-v)>.5*(front+w) for u,v,_,_,w,*_ in chosen),label
            chosen.append((x,y,r[i,2]-.12,yaw,front,depth,h,label))
            audit.append(('enebakk',2*i,round(float(d),1),label))
    seat(chosen,audit)
    with open(DATA/'oslo-places.csv','w',encoding='utf8',newline='') as f:
        for *q,label in chosen:
            f.write('31,'+','.join(f'{n:.4f}' for n in q)+','+label+'\n')
    print('sites',len(chosen),Counter(item[0] for item in audit))
    for row in sorted(audit):print(*row)
    villas=[]
    for entries in blocks.values():
        for x,y,l,w,a,h,typ in entries:
            if not (-220<x<2050 and -1750<y<2100) or typ not in ('house','yes','residential','detached','semidetached_house','terrace','apartments'):continue
            close=next(((d,i) for d,k,i in candidates(x,y) if k=='tryvann'),None)
            if not close:continue
            d,i=close
            if not 11.5<=d<64. or i*2>=1990. or l*w<60:continue
            if any(math.hypot(x-u,y-v)<max(f,b)*.55+6. for u,v,z,t,f,b,h0,s in chosen):continue
            r=tracks['tryvann']
            normal=(r[min(i+1,len(r)-1),:2]-r[max(0,i-1),:2])
            offset=(y-r[i,1])*normal[0]-(x-r[i,0])*normal[1]
            villas.append((2*i,round(math.copysign(d,offset),2),round(l,2),round(w,2)))
    with open(DATA/'tryvann-lots.csv','w',encoding='utf8',newline='') as f:
        csv.writer(f,lineterminator='\n').writerows(sorted(villas))
    print('Tryvann residential lots',len(villas))

if __name__=='__main__':
    main(sys.argv[1:])
