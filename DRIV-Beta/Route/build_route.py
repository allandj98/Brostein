"""Regenerate the DRIV climb locally from the included BRouter road export.

Geometry © OpenStreetMap contributors, ODbL 1.0. See Route/README.md.
Only Python's standard library is needed. X north, Y east, Z above start, in m.
"""
from bisect import bisect_right
from math import exp, hypot, radians, sin, cos, sqrt, ceil, degrees, atan2
from pathlib import Path
from xml.etree import ElementTree as ET
import csv as csv_module
import json
import re
from statistics import median

HERE = Path(__file__).resolve().parent
DATA = HERE.parent / 'Content' / 'DrivData'
LENGTH, RISE = 5590, 375
MARKS = [(0,'Gressbanen'),(570,'Krags vei'),(796,'Ankerveien'),
         (1374,'Besserud'),(1502,'Setra vei'),(1624,'Besserud nord'),(2212,'Restaurantsvingen'),
         (2340,'Holmenkollen restaurant'),(2760,'Holmenkollbakken'),
         (3024,'Holmenkollen kapell'),(3154,'Midtstubakken'),
         (4460,'Frognerseteren'),(4550,'Øvreseterveien'),(4756,'Holmenkollbanen'),
         (5090,'Øvresetertjern'),(5230,'Tryvannsveien'),(5558,'Segmentmål'),(5590,'Tryvann')]

def read_track():
    tree = ET.parse(HERE/'Driv-Tryvann-OSM.gpx')
    track = [(float(p.get('lat')), float(p.get('lon')), float(p.findtext('{*}ele')))
             for p in tree.findall('.//{*}trkpt')]
    if len(track) != 333:
        raise ValueError('Unexpected GPX. Check the alignment and all landmarks before changing the route.')
    return track

def scales(track):
    # WGS84 local tangent plane at the mid-latitude of this 3.6 km box.
    phi = radians((track[0][0] + track[-1][0])/2)
    e2 = 6.69437999014e-3
    v = 1-e2*sin(phi)**2
    return radians(6378137*(1-e2)/v**1.5), radians(6378137*cos(phi)/sqrt(v))

def metric(track):
    a,b,_ = track[0]
    n,e = scales(track)
    return [((lat-a)*n,(lon-b)*e,z) for lat,lon,z in track]

def distance(points):
    ds = [0.]
    for a,b in zip(points,points[1:]):
        ds.append(ds[-1]+hypot(b[0]-a[0],b[1]-a[1]))
    return ds

def interpolate(ds,ps,s):
    j = max(0,min(len(ds)-2,bisect_right(ds,s)-1))
    t = (s-ds[j])/(ds[j+1]-ds[j])
    return tuple(a+t*(b-a) for a,b in zip(ps[j],ps[j+1]))

def smooth(series,sigma):
    radius = ceil(3.5*sigma)
    # Linear extension avoids flattening the start/finish grade or bending
    # the last few metres of the road back into the frame.
    n = len(series)
    step = min(n-1,max(6,round(sigma)))
    pre,post = (series[step]-series[0])/step,(series[-1]-series[-1-step])/step
    ext = [series[0]-j*pre for j in range(radius,0,-1)]+series+[series[-1]+j*post for j in range(1,radius+1)]
    weights = [exp(-.5*(i/sigma)**2) for i in range(-radius,radius+1)]
    total = sum(weights)
    return [sum(x*y for x,y in zip(ext[j:j+len(weights)],weights))/total for j in range(n)]

def build(track):
    raw = metric(track)
    ds = distance(raw)
    if any(b<=a or b-a>200 for a,b in zip(ds,ds[1:])) or abs(ds[-1]-LENGTH)>40:
        raise ValueError('Unexpected duplicate, gap or road length')
    line = [interpolate(ds,raw,k*ds[-1]/round(ds[-1])) for k in range(round(ds[-1])+1)]
    # Filter across distance, not across GPX indices. Curves retain their
    # shape even when the source points are spaced irregularly.
    x,y,h = [smooth([p[k] for p in line],width) for k,width in enumerate((4.5,4.5,22))]
    road = [(a-x[0],b-y[0],(z-h[0])*RISE/(h[-1]-h[0])) for a,b,z in zip(x,y,h)]
    arc = distance(road)
    return [interpolate(arc,road,d*arc[-1]/LENGTH) for d in range(0,LENGTH+1,2)]

def fit_segment(road):
    # The local raster of road stations does not begin at the timing gate.
    # Register both tracks by translation only. Do not scale, rotate or
    # deform any bend in order to chase a noisy segment fix.
    with (HERE/'segment-2264963.csv').open(encoding='utf-8-sig',newline='') as f:
        samples = [tuple(map(float,r[:4])) for r in list(csv_module.reader(f))[1:]]
    if len(samples)!=161 or samples[-1][0]!=5561.2:
        raise ValueError('Check segment selection and gates.')
    shift=(18.,0.)
    for _ in range(12):
        found=[]
        for s,n,e,_z in samples:
            i=min(range(max(0,int(s/2)-25),min(len(road),int(s/2)+26)),
                  key=lambda j: (road[j][0]-n-shift[0])**2+(road[j][1]-e-shift[1])**2)
            found.append((2*i,road[i][0]-n,road[i][1]-e))
        shift=tuple(median(r[j] for r in found) for j in (1,2))
    err=[hypot(x-shift[0],y-shift[1]) for _,x,y in found]
    d=[r[0] for r in found]
    if (d[0],d[-1])!=(18,5558) or max(err)>8. or any(b<=a for a,b in zip(d,d[1:])):
        raise ValueError('Segment no longer aligned with the road')
    print(f'Segment 2264963: {len(samples)} matches, mean {sum(err)/len(err):.2f} m, max {max(err):.2f} m, gates {d[0]}/{d[-1]} m')
    # Use the segment's interval grades to avoid abrupt jumps in raw height.
    from segment_profile import profile as grade_profile
    return grade_profile(road,smooth)

def refresh_map(points):
    path=HERE/'DRIV-Tryvann.html'
    html=path.read_text(encoding='utf-8')
    data=json.dumps([[round(x,4),round(y,4),round(z,4)] for x,y,z in points],separators=(',',':'))
    html,n=re.subn(r'^const p=\[.*?\];','const p='+data+';',html,flags=re.M)
    if n!=1: raise ValueError('Expected the route viewer data line')
    path.write_text(html,encoding='utf-8',newline='\n')

def update_network(track,points):
    path = DATA/'oslo.json'
    graph = json.loads(path.read_text(encoding='utf-8-sig'))
    a,b,z0 = track[0]
    n,e = scales(track)
    geo = [[round(a+x/n,7),round(b+y/e,7),round(z0+z,2)] for x,y,z in points]
    for key,rev in [('climb',False),('climbR',True)]:
        r = graph[key]
        r['points'] = geo[::-1] if rev else geo
        r['marks'] = [dict(name=name,index=(LENGTH-s if rev else s)//2,surface='asphalt',urban=s<2400)
                      for s,name in (MARKS[::-1] if rev else MARKS)]
        r['from'],r['to'] = r['marks'][0]['name'],r['marks'][-1]['name']
        r['attribution'] = '© OpenStreetMap contributors, ODbL 1.0. BRouter. DRIV distance and height calibration.'
    graph['toCamp']['points'][0] = graph['toClimb']['points'][-1] = geo[0]
    # The timing line and the tower are separate places. Preserve access
    # to the former tower routes without teleporting from the finish.
    link = [geo[-1],[59.98548,10.66868,517],[59.98572,10.66834,519],
            [59.98579,10.66825,520],graph['fromTower']['points'][0]]
    graph['climb']['next'] = ['climbR','towerAccess']
    graph['towerAccess'] = {'from':'Tryvann','to':'Tryvannstårnet','points':link,
        'marks':[dict(index=i,name=name,surface='asphalt',urban=False)
                 for i,name in [(0,'Tryvann'),(4,'Tryvannstårnet')]],
        'next':['fromTower','kollen'],'approximate':True}
    path.write_text(json.dumps(graph,ensure_ascii=False,separators=(',',':')),encoding='utf-8')

def bends(points):
    def angle(i):
        a,b = points[i-3],points[i+3]
        return degrees(atan2(b[1]-a[1],b[0]-a[0]))
    turns = []
    for i in range(18,len(points)-18):
        delta = (angle(i+15)-angle(i-15)+180)%360-180
        if abs(delta)>40:
            turns.append((2*i,round(delta,1)))
    peaks = []
    for d,yaw in sorted(turns,key=lambda p:-abs(p[1])):
        if all(abs(d-j)>75 for j,_ in peaks):
            peaks.append((d,yaw))
    return sorted(peaks)

if __name__ == '__main__':
    raw = read_track()
    pts = fit_segment(build(raw))
    print(f'GPX {len(raw)} points, {distance(metric(raw))[-1]:.1f} m. Smoothed XY {distance(pts)[-1]:.1f} m.')
    print('Strongest turns across 60 m, + right / - left:',bends(pts))
    print(f'{len(pts)} samples, {LENGTH} simulation metres, {pts[-1][2]:.1f} m rise.')
    csv = ''.join(f'{x:.4f},{y:.4f},{z:.4f}\n' for x,y,z in pts)
    (DATA/'tryvann.csv').write_text(csv,encoding='ascii',newline='\n')
    update_network(raw,pts)
    refresh_map(pts)
