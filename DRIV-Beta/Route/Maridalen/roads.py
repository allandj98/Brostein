"""Road geometry for DRIV, in the common Gressbanen metre frame.

python roads.py <directory-with-osm.json-and-dtm.tiff> <output-directory>
Source centre lines: © OpenStreetMap contributors, ODbL 1.0, via BBBike Oslo.
Heights: © Kartverket, DTM, CC BY 4.0, 10 m terrain grid. Bridges and tunnels
are interpolated between approaches. Widths, markings and kerbs are approximated
from OSM road classes. Ring 3 is a virtual game course only.
"""
from pathlib import Path
import collections, json, math, sys
from math import radians, tan, cos, sqrt, sin, ceil
from heapq import heappush, heappop
import numpy as np
from PIL import Image

def utm(lon,lat):
    phi=radians(lat)
    e=.00669437999
    t=tan(phi)**2
    c=e/(1-e)*cos(phi)**2
    a=cos(phi)*radians(lon-15)
    n=6378137/sqrt(1-e*sin(phi)**2)
    m=6378137*((1-e/4-3*e**2/64-5*e**3/256)*phi-(3*e/8+3*e**2/32+45*e**3/1024)*sin(2*phi)+(15*e**2/256+45*e**3/1024)*sin(4*phi)-35*e**3/3072*sin(6*phi))
    return (.9996*n*(a+(1-t+c)*a**3/6+(5-18*t+t*t+72*c-58*e/(1-e))*a**5/120)+500000,.9996*(m+n*tan(phi)*(a*a/2+(5-t+9*c+4*c*c)*a**4/24+(61-58*t+t*t+600*c-330*e/(1-e))*a**6/720)))
origin=np.array(utm(10.67387,59.952624));theta=radians(3.745)
R=np.array([[sin(theta),cos(theta)],[cos(theta),-sin(theta)]])
def local(ar):return (np.array(ar)-origin)@R
def glob(ar):return origin+np.array(ar)@R

def chain(p):
    return np.r_[0, np.linalg.norm(np.diff(p[:,:2],axis=0),axis=1).cumsum()]

def sample(arr,s):
    distance=chain(arr)
    return np.column_stack([np.interp(s,distance,v) for v in arr.T])

def smooth(v,sigma,loop=False):
    r=ceil(sigma*3.5)
    t=np.arange(-r,r+1)
    w=np.exp(-.5*(t/sigma)**2)
    a=np.pad(v[:-1] if loop else v,r,mode='wrap' if loop else 'edge')
    b=np.convolve(a,w/w.sum(),'valid')
    return np.r_[b,b[0]] if loop else b

def graph_of(ways):
    # Allow motor roads for the closed, virtual game course. Respect the
    # directional carriageways and ramp geometry on the Ring 3 section.
    graph=collections.defaultdict(list)
    for t,p in ways:
        if t.get('highway') not in ('trunk','primary','secondary','tertiary','residential','unclassified',
            'motorway','trunk_link','motorway_link','primary_link','secondary_link','tertiary_link','living_street','service'):continue
        if t.get('access') in ('no','private') or t.get('motor_vehicle')=='no':continue
        for a,b in zip(p,p[1:]):
            a,b=tuple(a),tuple(b)
            length=math.hypot((a[0]-b[0])*55700,(a[1]-b[1])*111400)
            if length>700:continue
            if t['highway']=='service':length*=3
            if t.get('oneway')!='-1':graph[a].append((length,b,t))
            if t.get('oneway')!='yes' and t.get('junction')!='roundabout':graph[b].append((length,a,t))
    return graph

def path_between(graph,start,end):
    q=[(0,start)]
    dist={start:0}
    prev={}
    while q:
        d,a=heappop(q)
        if d>dist[a]:continue
        if a==end:break
        for cost,b,data in graph[a]:
            if d+cost<dist.get(b,1e7):
                dist[b]=d+cost
                prev[b]=(a,data)
                heappush(q,(d+cost,b))
    if end not in prev:raise ValueError(('route disconnected',start,end))
    result=[]
    b=end
    while b!=start:
        a,t=prev[b]
        result.append((a,b,t))
        b=a
    return result[::-1]

def route_edges(ways):
    graph=graph_of(ways)
    pts=list(graph)
    grid=np.array([utm(*p) for p in pts])
    def combine(points):
        keys=[]
        for p in points:
            d=np.sum((grid-p)**2,axis=1)
            i=np.argmin(d)
            if d[i]>4.:raise ValueError(('waypoint moved',p,grid[i]))
            keys.append(pts[i])
        return sum([path_between(graph,a,b) for a,b in zip(keys,keys[1:])],[])
    # Cars and rider follow the eastbound lanes through both long tunnels.
    approach=[(258468,6654034),(258242,6652855),(257563,6651526),(257491,6651445),
              (258706,6652228),(262104,6653625),(263303,6653790),(263557,6654467),
              (264120,6655266)]
    # A common tangent on the museum forecourt joins the two routes. One circuit
    # includes this access loop, the Skar turn and two passages through Hammeren.
    finish=[(264565,6655059),(264619,6655084),(264630,6655101),(264619,6655111)]
    around=[finish[-1],(264586,6655093),(264565,6655059),(263742,6655359),
            (263214,6658379),(265005,6661694),(264883,6661892),(264945,6661899),
            (264954,6661824),(265005,6661694),(265182,6660831),
            (264110,6658712),(263214,6658379),(263742,6655359)]
    # Enforce passage on Gamle Maridalsvei on the outbound leg.
    around.insert(5,utm(10.7621652,60.0035173))
    return {'ring3':combine(approach+finish),'maridalen':combine(around+finish)}

def dtm_height(utm_xy,dtm):
    e=(utm_xy[:,0]-257000)/10-.5
    n=(6671000-utm_xy[:,1])/10-.5
    i=n.astype(int); j=e.astype(int)
    assert np.min(i)>=0 and np.min(j)>=0 and np.max(i)+1<dtm.shape[0] and np.max(j)+1<dtm.shape[1]
    a=n-i; b=e-j
    return ((dtm[i,j]*(1-b)+dtm[i,j+1]*b)*(1-a)+(dtm[i+1,j]*(1-b)+dtm[i+1,j+1]*b)*a)

def runs(seq):
    start=0
    for i in range(1,len(seq)+1):
        if i==len(seq) or seq[i]!=seq[start]:
            yield start,i,seq[start]
            start=i

def geometry(edges,dtm,loop):
    vertices=np.array([utm(*a) for a,b,t in edges]+[utm(*edges[-1][1])])
    if not loop: vertices[0]=origin
    raw_chain=chain(vertices)
    s=np.linspace(0,raw_chain[-1],round(raw_chain[-1])+1)
    xy=sample(vertices,s)
    x,y=[smooth(series,3.8,loop) for series in xy.T]
    p=np.column_stack([x,y])
    if not loop:
        p[:24]+=(origin-p[0])*np.linspace(1,0,24)[:,None]
    length=chain(p)
    count=round(length[-1]/2)
    stations=np.linspace(0,length[-1],count+1)
    curve=sample(p,stations)
    d=np.interp(stations,length,s)
    index=np.searchsorted(raw_chain,d,side='right')-1
    tags=[edges[min(i,len(edges)-1)][2] for i in index]
    height=dtm_height(curve,dtm)
    tunnels=[]
    for a,b,tun in runs([t.get('tunnel')=='yes' for t in tags]):
        if tun:
            name=tags[a].get('name','Avkjøring Nydalen')
            tunnels.append([2*a,2*b,name])
            height[a:b]=np.linspace(height[a-1],height[b],b-a+2)[1:-1]
    # DTM gives the riverbed under bridges. Interpolate the deck between
    # approaches to avoid a false descent into the Akerselva.
    for a,b,bridge in runs([t.get('bridge')=='yes' for t in tags]):
        if bridge:
            margin=25 if tags[a].get('name')=='Kjelsåsveien' else 7
            lo=a-margin; hi=b+margin
            height[lo:hi+1]=np.linspace(height[lo],height[hi],hi-lo+1)
    height=smooth(height,10.,loop)
    if not loop:
        height[:100]+=np.linspace(1,0,100)*(139.5-height[0])
    return np.column_stack([local(curve),height]),tags,tunnels

def same_deck(p):
    """Pin return height to the original road deck on shared carriageways.
    At a fork fade to each independent height curve over the first 18 m.
    """
    for a,b,lo,hi in [(8706,8764,8100,8340),(13360,16656,970,4390),(16704,17620,0,1050)]:
        line=p[lo//2:hi//2]
        vector=np.diff(line[:,:2],axis=0)
        norm=np.sum(vector*vector,axis=1)
        for i in range(a//2-9,b//2+10):
            pos=p[i,:2]
            t=np.clip(np.sum((pos-line[:-1,:2])*vector,axis=1)/norm,0,1)
            diff=line[:-1,:2]+vector*t[:,None]-pos
            dist2=np.sum(diff*diff,axis=1)
            j=np.argmin(dist2)
            z=line[j,2]+t[j]*(line[j+1,2]-line[j,2])
            influence=np.clip(min((i-a//2+9)/9,(b//2+9-i)/9),0,1)
            p[i,2]+=(z-p[i,2])*influence

def nearest(p,xy,lo=0,hi=None):
    return lo*2+int(2*np.argmin(np.sum((glob(p[lo:hi,:2])-xy)**2,axis=1)))

def metadata(name,p,tags,tunnels):
    total=(len(p)-1)*2
    widths=np.full(len(p),3.25)
    flags=np.zeros(len(p),int)
    roads=[[0,total]]
    motorway=[]
    if name=='ring3':
        r=[i for i,t in enumerate(tags) if t.get('highway')=='trunk' and t.get('maxspeed')=='70']
        motorway=[min(r)*2,(max(r)+1)*2]
        marks=[[0,'Gressbanen'],[1678,'Sørkedalsveien'],[2408,'Morgedalsvegen'],[3082,'Husebybakken'],
               [motorway[0],'Ring 3'],[6478,'Smestadtunnelen'],[8934,'Ullevål'],[10320,'Tåsentunnelen'],
               [motorway[1],'Nydalen'],[12596,'Frysjaveien'],[13598,'Kjelsåsveien'],[total,'Teknisk museum']]
    else:
        roads=[[0,8706],[8764,13360],[16656,16704],[17620,total]]
        # The route returns on the same centreline near Skar, in the valley
        # south of Hammeren, and at the museum. Build each road surface once.
        marks=[[0,'Teknisk museum'],[1018,'Brekke'],[4300,'Hammeren'],[4342,'Gamle Maridalsvei'],
               [nearest(p,utm(10.763058,60.004362)),'Maridalen skole'],[8476,'Skar'],[8772,'Maridalsveien'],
               [13366,'Hammeren'],[16666,'Brekke'],[total,'Teknisk museum']]
    for i,t in enumerate(tags):
        group=t.get('highway')
        if group in ('secondary','primary'):
            flags[i]=32|1
            widths[i]=3.52
        elif group=='residential':
            flags[i]=32
            widths[i]=2.95
        elif group=='service':
            flags[i]=256
            widths[i]=3.02
        elif group=='tertiary' and name=='ring3':
            flags[i]=32
            widths[i]=3.31
        elif group in ('trunk','trunk_link'):
            flags[i]=4|8
            widths[i]=3.58
        else:
            flags[i]=16
            widths[i]=2.95 if t.get('name')=='Gamle Maridalsvei' else 3.14
        if t.get('junction')=='roundabout':flags[i]=256
        if motorway and motorway[0]<=2*i<motorway[1]:
            flags[i]=1024|4|8
            widths[i]=4.10
        if t.get('tunnel')=='yes':flags[i]|=2048
    for station,label in marks:
        if label in ('Hammeren','Brekke','Maridalsveien','Skar','Morgedalsvegen','Frysjaveien','Kjelsåsveien'):
            flags[max(0,station//2-9):station//2+10]=256
    if name=='maridalen':
        for lo,hi in [(42,100),(8212,8248),(8680,8710),(16648,16714),(17590,17660)]:
            flags[lo//2:hi//2]=256
    sections=[[a*2,b*2,w,f] for a,b,(w,f) in runs(list(zip(widths.tolist(),flags.tolist())))]
    speeds=[[a*2,b*2,v] for a,b,v in runs([t.get('maxspeed') for t in tags]) if v]
    return dict(motorway=motorway,tunnels=tunnels,marks=marks,roads=roads,sections=sections,
                speeds=speeds,length=total,ascent=round(float(np.sum(np.maximum(0,np.diff(p[:,2])))),1))

def check(name,p,summary):
    if name=='ring3':
        assert summary['length']==14218
        assert summary['motorway']==[5020,11568]
        assert [(a,b) for a,b,_ in summary['tunnels']]==[(4798,4840),(6478,6972),(10320,11642)]
        assert np.allclose(p[0],[0.,0.,139.5])
    else:
        assert summary['length']==17702
        assert np.array_equal(p[-1],p[0])
        assert np.dot(p[1,:2]-p[0,:2],p[-1,:2]-p[-2,:2])>3.9
    ds=np.diff(chain(p))
    assert np.all(np.isfinite(p)) and np.min(ds)>1.7 and np.max(ds)<2.3
    assert np.max(np.abs(np.diff(p[:,2])))<.5
    assert all(0<=a<b<=summary['length'] and a%2==b%2==0 for a,b in summary['roads'])
    assert summary['sections'][0][0]==0 and summary['sections'][-1][1]==len(p)*2

if __name__=='__main__':
    d=Path(sys.argv[1]); out=Path(sys.argv[2])
    out.mkdir(parents=True,exist_ok=True)
    ways,_=json.loads((d/'osm.json').read_text('utf8'))
    dtm=np.array(Image.open(d/'dtm.tiff'),float)
    assert dtm.shape==(2100,1300)
    curves={name:geometry(edges,dtm,name=='maridalen') for name,edges in route_edges(ways).items()}
    # Both rides leave the same museum forecourt. Match the approach position,
    # elevation and tangent exactly for the subsequent through-route.
    link=curves['ring3'][0]
    lap=curves['maridalen'][0]
    if len(lap)!=8852 or len(link)!=7110:
        raise ValueError('Roads changed. Review junctions and landmark stations before replacing game data.')
    # A 10 m terrain raster cannot encode two superimposed decks. Restore
    # the bridge approach across Husebybakken and allow vertical clearance
    # under both the Ring 3 carriageway and the Nydalen surface junction.
    # These short vertical adjustments are modelled, not surveyed.
    station=np.arange(len(link))*2
    link[2490:2561,2]=np.linspace(link[2490,2],link[2560,2],71)
    link[:,2]-=3.8*np.exp(-.5*((station-4822)/60.)**2)
    link[:,2]-=3.6*np.exp(-.5*((station-11598)/125.)**2)
    assert link[5058//2,2]-link[4822//2,2]>7.5
    assert link[11852//2,2]-link[11598//2,2]>7.5
    same_deck(lap)
    blend=np.clip(np.linspace(0,1.4,25),0,1)[:,None]
    link[-25:]+=blend*(lap[-25:]-link[-25:])
    assert np.allclose(link[-2:],lap[-2:])
    for name,(p,tags,tunnels) in curves.items():
        summary=metadata(name,p,tags,tunnels)
        check(name,p,summary)
        print(name, summary['length'],summary['ascent'],summary['motorway'],summary['tunnels'],summary['marks'])
        np.savetxt(out/(name+'.csv'),p,fmt='%.4f',delimiter=',')
        (out/(name+'.json')).write_text(json.dumps(summary,ensure_ascii=False,indent=1),'utf8')
