"""Validate the selected Slate card and gallery against its current service data.
Run on the unmodified 16:9 UE screenshots taken by run48 or Selector48.
"""
import argparse, json, re
from pathlib import Path
from collections import Counter

qa=Path(__file__).resolve().parent
root=qa.parents[3]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('folder',type=Path)
parser.add_argument('--photos',type=Path,help='A folder of original 640x320 RoutePhotos JPEGs to match against Slate.')
parser.add_argument('--all',action='store_true',help='Require all 16 cards in the service catalogue.')
args=parser.parse_args()
folder=root/args.folder
def read(f):return f.read_text(encoding='utf-8-sig').strip()
data=json.loads(read(folder/'state.json'))
catalog={r['id']:r for r in data['routes'] if r['id'].startswith('fr-')}
mains={k for k,r in catalog.items() if not r.get('parent')}
if args.all:assert len(mains)==16 and len(catalog)==28
for k,r in catalog.items():
    assert (r.get('parent') or k) in mains
    b=root/'build'/'data'/k
    meta=json.loads(read(b.with_suffix('.meta')))
    assert r['country']=='Frankrike' and r['area']==meta['area'] and r['type']==meta['kind']
    assert r['length']==round(meta['km']*1000) and r['ascent']==meta['ascent']
    for key in ['cobbles','warmup','longest','concrete','seconds220','seconds280','seconds300']:
        assert meta[key]==r[key],(k,key,meta[key],r[key])
    assert len(r['routeMap'])>2 and len(r['profile'])>2,k
    spans=[l.split('\t') for l in read(b.with_suffix('.bin')).splitlines()if l.startswith('S\t')]
    metres=lambda surface:round(sum(float(row[2])-float(row[1]) for row in spans if row[4]==surface))
    assert r['concrete']==metres('concrete') and r['cobbles']==metres('cobble')
    assert r['area']!='roubaix' or abs(r['concrete']-800)<=2
    if r['area']=='ventoux':assert 80<=r['concrete']<=260
    if r.get('parent'):
        base=catalog[r['parent']]
        assert base['routeMap']!=r['routeMap'] and base['profile']!=r['profile'],k

def compare(shot,source):
    # The lower left corner of the large photo contains the 1/2 badge.
    # Its lower right corner is covered by the thumbnail. Sample above both.
    import cv2
    import numpy as np
    frame=cv2.imread(str(shot))
    h,w=frame.shape[:2]
    scale=w/1440
    assert abs(h-810*scale)<2
    correlations=[]
    for i,(x,y,size)in enumerate([(680,249,386),(953,379,102)],1):
        path=args.photos/f'{source}-{i}.jpg'
        expected=cv2.imread(str(path))
        assert path.stat().st_size<=600000 and expected.shape[:2]==(320,640)
        u,v=round(x*scale),round(y*scale)
        dx,dy=round(size*scale),round(size*.5*scale)
        sample=frame[v:v+dy,u:u+dx]
        expected=cv2.resize(expected,(dx,dy),interpolation=cv2.INTER_AREA)
        end=int(dy*.62) if i==1 else dy-2
        value=float(cv2.matchTemplate(sample,expected[2:end,2:-2],cv2.TM_CCOEFF_NORMED).max())
        assert np.isfinite(value) and value>.72,(shot.name,path.name,value)
        correlations.append(round(value,3))
    return correlations

steps=read(folder/'plan.txt').splitlines()
cards=[]
for f in sorted(folder.glob('card-*.txt'),key=lambda p:int(p.stem.split('-')[-1])):
    i=int(f.stem.split('-')[-1])
    assert steps[i]=='route-index'
    route,main,gallery,n,maplen,proflen,cement=read(f).split('|')
    if route not in catalog:continue
    r=catalog[route]
    assert main==(r.get('parent') or route)
    assert gallery in (route,main),(route,main,gallery)
    assert int(maplen)==len(r['routeMap']) and int(proflen)==len(r['profile'])
    assert int(cement)==r['concrete']
    assert read(folder/f'index-{i}.txt').splitlines()[0]==route
    d=dict(step=i,selection=route,card=main,source=gallery,sides=int(n),concrete=int(cement))
    if i+1<len(steps) and steps[i+1].startswith(('shot Menu-fr-','shot Variant-','shot Area-','shot France')):
        shot=folder/(steps[i+1][5:]+'.png')
        assert shot.is_file(),shot
        if shot.stem.startswith('Menu-fr-'):assert route==shot.stem[5:]
        if shot.stem.startswith('Variant-'):assert route=='fr-'+shot.stem[8:]
        if shot.stem.startswith('Area-'):assert r['area']==shot.stem[5:]
        d['screenshot']=shot.name
        if args.photos:d['correlation']=compare(shot,gallery)
    cards.append(d)
assert cards
if args.photos:assert any(c.get('correlation') for c in cards)
report={'catalogue':len(catalog),'mains':len(mains),'cards':cards}
(qa/(folder.name+'-cards.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
print('PASS',folder.name,len(catalog),'routes,',len(cards),'detail views,',sum('correlation' in c for c in cards),'matched photo pairs, Ventoux progress',dict(Counter(c['sides']for c in cards)))
