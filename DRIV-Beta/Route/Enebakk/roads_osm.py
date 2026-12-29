"""Stream an Oslo BBBike XML extract. Keep public transit and civic data only."""
from html import unescape
from pathlib import Path
import gzip, json, sys

def extract(src, out):
    keys=set('addr:street addr:housenumber piste:type aerialway amenity highway public_transport leisure sport bus railway place name ref admin_level boundary shop tourism brand shelter bench route natural man_made building'.split())
    nodes,ways,parents={},{},{}
    shape=[]
    selected=[]
    mode=''
    with gzip.open(src,'rb') as data:
        for row in data:
            if row.startswith(b'  <node '):
                lat,lon=row.split(b' lat="')[1].split(b'" lon="')
                x,y=float(lon.split(b'"')[0]),float(lat)
                mode=''
                if 10.77<x<11.21 and 59.70<y<59.97:
                    ident=row.split(b'"')[1]
                    nodes[ident]=(x,y)
                    if not row.rstrip().endswith(b'/>'):
                        tags={};shape=[(x,y)];mode='N'
            elif row.startswith(b'  <way '):
                ident=row.split(b'"')[1]
                mode='W';tags={};shape=[]
            elif row.startswith(b'  <relation '):
                ident=row.split(b'"')[1]
                mode='R';tags={};shape=[];refs=[]
            elif mode and row.startswith(b'    <nd '):
                p=nodes.get(row.split(b'"')[1])
                if p:shape.append(p)
            elif mode=='R' and row.startswith(b'    <member type="way"'):
                ref=row.split(b'"')[3]
                if ref in ways:refs.append(ref)
            elif mode and (shape or mode=='R') and row.startswith(b'    <tag '):
                pair=row.split(b'"')
                k=pair[1].decode()
                if k in keys:tags[k]=unescape(pair[3].decode('utf8'))
            elif mode and row.startswith(b'  </'):
                if mode=='W' and shape:ways[ident]=shape
                if mode=='R' and tags.get('admin_level') in ('4','6','7','8') and tags.get('boundary')=='administrative':
                    for ref in refs:parents.setdefault(ref,[]).append(tags.get('name',''))
                elif shape and ((tags.get('addr:street') in ('Øvre Rælingsveg','Øvre Rælingsvei','Tangerudvegen') and tags.get('addr:housenumber') in ('194','1')) or 'piste:type' in tags or 'aerialway' in tags or tags.get('highway')=='bus_stop' or 'public_transport' in tags or 'place' in tags
                     or tags.get('amenity') in ('shelter','fuel','school','place_of_worship','townhall','library','fire_station','bus_station','cafe','fast_food','restaurant')
                     or tags.get('shop') in ('supermarket','convenience','mall') or 'sport' in tags
                     or tags.get('leisure') in ('sports_centre','pitch','stadium') or tags.get('railway')=='station'
                     or tags.get('natural')=='water' and 'name' in tags):
                    selected.append((mode+ident.decode(),tags,shape))
                mode=''
    with Path(out).open('w',encoding='utf8') as f:
        for ref,labels in parents.items():
            selected.append(('W'+ref.decode(),{'border':labels},ways[ref]))
        for item in selected:f.write(json.dumps(item,separators=(',',':'),ensure_ascii=False)+'\n')
    print('Transit, landmarks and civic boundaries',len(selected),len(parents))

if __name__=='__main__':extract(*sys.argv[1:])
