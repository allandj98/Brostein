import re, gzip,json,collections
from pathlib import Path
import sys
d=Path(sys.argv[1])
valid=False;node={};data=[];single=[];tags={}
with gzip.open(d/'Oslo.osm.gz','rb') as f:
 for line in f:
    if line.startswith(b'  <node '):
        ll=line.split(b' lat="')[1]
        lat=float(ll.split(b'"')[0])
        valid=False
        if 59.94<lat<60.032:
            lon=float(ll.split(b'lon="')[1].split(b'"')[0])
            if 10.54<lon<10.697:
                node[line.split(b'"')[1]]=(lon,lat)
                valid=True;tags={}
    elif line.startswith(b'  <way '):break
    elif valid and line.startswith(b'    <tag '):
        k,v=line.decode().split('"')[1:4:2];tags[k]=v
    elif valid and line.startswith(b'  </node') and tags:
        single.append((tags,[lon,lat]))
 tags={};ps=[]
 for line in f:
    if line.startswith(b'    <nd '):
        p=node.get(line.split(b'"')[1])
        if p:ps.append(p)
    elif line.startswith(b'    <tag ') and ps:
        k,v=line.decode().split('"')[1:4:2];tags[k]=v
    elif line.startswith(b'  </way'):
        if len(ps)>1 and (tags.keys() & {'landuse','building','golf','natural','leisure','waterway','tourism','highway','amenity','water','barrier','sport'}):data.append((tags,ps))
        tags={};ps=[]
    elif line.startswith(b'  <relation'):break
(d/'osm.json').write_text(json.dumps([data,single],separators=(',',':')),encoding='utf8')
print(len(node),len(data),len(single),collections.Counter(t.get('golf')for t,p in data))
for t,p in data+single:
 if re.search('Bogstad|Skansebakken|Sørkedalen kirke|Stubberud|Oslo Golf|Fossum gård',t.get('name','')) and not t.get('highway'):print(t['name'],len(p),str(p)[:36],t.get('building'),t.get('natural'))
