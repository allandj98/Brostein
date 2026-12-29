"""Project public mapped bus stops, boundaries and roadside signs onto the race."""
import csv, json, math, sys
from pathlib import Path
from collections import defaultdict
import numpy as np
from course import scene, OUTPUT

r=np.loadtxt(OUTPUT/'enebakk.csv',delimiter=',')
theta=np.arctan2(*np.gradient(r[:,:2],axis=0).T[::-1])
cells=defaultdict(list)
for i,(x,y,_) in enumerate(r):cells[(int(x//150),int(y//150))].append(i)

def locate(x,y,radius=1):
    a,b=int(x//150),int(y//150)
    matches=[j for u in range(a-radius,a+radius+1) for v in range(b-radius,b+radius+1) for j in cells.get((u,v),())]
    if not matches:return None
    q=[x,y]-r[matches,:2]
    best=np.argmin(q[:,0]**2+q[:,1]**2)
    i=matches[best]
    dx,dy=q[best]
    return 2*i,round(math.copysign(math.hypot(dx,dy),dy*math.cos(theta[i])-dx*math.sin(theta[i])),2)

def borders(points):
    for a,b in zip(points,points[1:]):
        dx,dy=b-a
        if max(abs(dx),abs(dy))>3000:continue
        c=r[:-1,:2]-a
        u,v=np.diff(r[:,:2],axis=0).T
        det=dx*v-dy*u
        det[abs(det)<1e-9]=np.nan
        s=(c[:,0]*v-c[:,1]*u)/det
        t=(dy*c[:,0]-dx*c[:,1])/det
        for i in np.flatnonzero((s>=0)&(s<1)&(t>=0)&(t<1)):yield 2*i

def scan(path, east=False):
    found=[]
    for line in open(path,encoding='utf8'):
        ident,tags,shape=json.loads(line)
        if east and not ('highway' in tags or 'public_transport' in tags):continue
        name=tags.get('name','')
        if 'border' in tags:
            points=np.array([scene.loc(p) for p in shape])
            near=[locate(*p) for p in points]
            for j in range(1,len(points)):
                if not near[j] and not near[j-1] and np.linalg.norm(points[j]-points[j-1])<120:continue
                for s in borders(points[j-1:j+1]):
                    print('BORDER',s,ident,tags['border'])
            continue
        lon,lat=np.mean(shape[:-1] if len(shape)>1 and shape[0]==shape[-1] else shape,axis=0)
        x,y=scene.loc((lon,lat))
        inpark=59.91<lat<59.95 and 11.03<lon<11.08
        hit=locate(x,y,6 if inpark or 'place' in tags else 1)
        if not hit:continue
        s,offset=hit
        if east and not 35290<=s<61884:continue
        if ('highway' in tags and tags['highway']=='bus_stop') or tags.get('public_transport')=='platform' and tags.get('bus')!='no':
            if name and abs(offset)<29 and 'railway' not in tags:
                found.append((s,offset,ident,name,tags.get('shelter','')))
        elif name and (abs(offset)<140 or 'place' in tags or inpark and ('sport' in tags or 'Mari' in name)) or inpark and ('aerialway' in tags or tags.get('addr:housenumber')=='194' or 'piste:type' in tags):
            label=tags.get('place') or tags.get('sport') or tags.get('shop') or tags.get('amenity') or tags.get('railway') or tags.get('aerialway') or tags.get('piste:type') or tags.get('addr:street','-')
            print(s,offset,ident,name,label,round(lon,6),round(lat,6))
    return sorted(found)


# Mark entrances just before the centre/stop of each district. Locations
# and names are references for the game, not a survey of physical signs.
districts={320:'Bogerud',1810:'Bøler',2810:'Ulsrud',4160:'Hellerud',5570:'Tveita',
           6650:'Haugerud',7560:'Trosterud',8820:'Lindeberg',9850:'Furuset',
           12140:'Karihaugen',12930:'Visperud',15060:'Skårer',16350:'Finstadjordet',
           20728:'Strømmen',22082:'Øvre Rælingen',24740:'Fjerdingby',27910:'Smestad',
           33290:'Nordby',38210:'Flateby',47770:'Kirkebygda',55590:'Ytre Enebakk',
           62210:'Durud',66810:'Fjell',69150:'Krokhol',74088:'Klemetsrud',77830:'Ljabru',
           79780:'Sæter',81570:'Skullerud'}
# Crossing W50041722 near 21.16 km produces a six-metre in/out sliver.
# Ignore this sliver when following the smoothed racing line.
towns={12708:'Lørenskog',20578:'Rælingen',20808:'Lillestrøm',21398:'Rælingen',
       37568:'Enebakk',64736:'Nordre Follo',72486:'Oslo'}
outlets={6294:(-1,'REMA 1000 Tveita'),9190:(1,'KIWI Lindeberg'),9832:(-1,'KIWI Furuset'),76214:(-1,'Joker Klemetsrud'),6490:(1,'KIWI Hellerudveien'),7110:(1,'Extra Haugerud'),7848:(1,'KIWI Trosterud'),
         13192:(1,'Joker Visperud'),15470:(-1,'Extra Triaden'),15560:(-1,'MENY Triaden'),
         15690:(-1,'KIWI Skårersletta'),15858:(1,'REMA 1000 Løkenhagen'),16666:(1,'Extra Finstadjordet'),
         21908:(-1,'Extra Rælingen'),22116:(-1,'KIWI Slynga'),25686:(1,'REMA 1000 Marikollen'),
         39142:(1,'SPAR Flateby'),48558:(1,'Joker Enebakk'),56856:(1,'KIWI Ytre Enebakk'),
         57352:(1,'REMA 1000 Vågsenteret')}
stations={1202:'Bogerud',2248:'Bøler',7014:'Haugerud',7732:'Tvetenveien',7840:'Trosterud',83464:'Skullerud'}

def build(path):
    bus=scan(path)+scan(Path(__file__).parent/'cache/akershus.jsonl',east=True)
    rows=[]
    fixed=[]
    def add(k,s,d,name,heading=0):
        rows.append((k,int(s),round(d,2),round(heading,5),name))
        if k not in ('metro','church','hall'):fixed.append((s,d))
    for s,label in towns.items():add('municipality',s,6.4,label)
    for s,label in districts.items():add('place',s,5.8,label)
    # Keep the shopping centre pylon clear of Dr. Food's front window.
    for s,(sign,label) in outlets.items():add('shop',s+5 if s==25686 else s-18,sign*5.84,label)
    add('food',25044,-6.35,'Fjerdingby Pizza & Grill')
    add('food',25674,6.12,'Dr. Food')
    add('sport',25232,6.2,'Marikollen idrettspark')
    for s,name in stations.items():add('metro',s,-25,name)
    # Present stops in pairs, retaining the side from the surveyed platform.
    # Exclude bus terminals and adjacent service streets. A point and a
    # platform polygon often describe one stop. Keep one shelter per side.
    import re
    shelters=[]
    for s,d,ref,name,roof in sorted(bus,key=lambda x:(x[4]!='yes',x[2][0]!='W',abs(x[1]))):
        if abs(d)>17 or s<85 or s>83150 or (abs(d)<1.5 and not roof and ref[0]=='W'):continue
        name=re.sub(r' \([A-Z]\)$','',name).replace('Sstalsberghagen','Stalsberghagen').strip()
        if not name or len(name)>38 or ',' in name:continue
        if any(d*q>0 and abs(s-p)<(80 if lab==name else 29) for p,q,lab in shelters):continue
        if any(abs(s-p)<11 and d*q>0 for p,q in fixed):continue
        # Lay the boarding edge outside the asphalt on narrow sections.
        D=math.copysign(max(6.64,min(abs(d),10.8)),d)
        if any(abs(s-p)<7 for p in (83484-x for x in (100,200,300,500,1000,2000,3000,5000,*range(10000,80000,10000)))):continue
        shelters.append((s,D,name))
        add('bus',s,D,name,0 if d>0 else math.pi)
    # Separate list of marked boarding points with no shelter in the source.
    bare=sorted({s for s,d,ref,name,roof in bus if roof=='no' and any(s==at for at,off,lab in shelters)})
    with (OUTPUT/'enebakk-stops.csv').open('w',encoding='utf8',newline='') as f:
        for s in bare:f.write(str(s)+'\n')
    with (OUTPUT/'enebakk-roadside.csv').open('w',encoding='utf8',newline='') as f:
        csv.writer(f,lineterminator='\n').writerows(sorted(rows,key=lambda q:q[1]))
    print('Transit stops',len(shelters),'roadside records',len(rows))

if __name__=='__main__':build(sys.argv[1])
