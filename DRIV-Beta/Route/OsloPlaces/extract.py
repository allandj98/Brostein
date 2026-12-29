"""Stream the BBBike XML extract without retaining edit history or user data."""
import gzip, html, json, sys
from pathlib import Path

KEEP = {x.encode() for x in ('name','brand','shop','amenity','leisure','tourism','building','height',
                             'building:levels','operator','healthcare','railway','historic','religion','disused')}

def read(source, out):
    nodes, ways = {}, {}
    name = ''
    valid=False
    with gzip.open(source,'rb') as src, open(out,'w',encoding='utf8',newline='\n') as target:
        for line in src:
            if line.startswith(b'  <node '):
                lat,lon = line.split(b' lat="')[1].split(b'" lon="')
                pt = float(lon.split(b'"')[0]),float(lat)
                valid = 10.46<pt[0]<11.23 and 59.65<pt[1]<60.07
                if valid:
                    nodes[line.split(b'"')[1]]=pt
                    tags={}; shape=[pt]; name='node'
            elif line.startswith(b'  <way '):
                valid=True; tags={}; shape=[]; name='way'; key=line.split(b'"')[1]
            elif line.startswith(b'  <relation '):
                valid=True; tags={}; shape=[]; name='relation'
            elif valid and line.startswith(b'    <nd '):
                p=nodes.get(line.split(b'"')[1])
                if p is not None: shape.append(p)
            elif valid and line.startswith(b'    <member type="way"'):
                ref=line.split(b'"')
                if ref[5] in (b'outer',b'') and ref[3] in ways:
                    shape.extend(ways[ref[3]])
            elif valid and line.startswith(b'    <tag '):
                ts=line.split(b'"')
                if ts[1] in KEEP:
                    tags[ts[1].decode()]=html.unescape(ts[3].decode('utf8'))
            elif valid and line.startswith(b'  </') and shape:
                if name=='way' and len(shape)>2: ways[key]=shape
                if 'building' in tags or (tags.keys() & {'amenity','shop','leisure','tourism','railway','healthcare','historic'}
                                         and (tags.keys() & {'brand','name','operator'} or tags.get('amenity')=='fuel')):
                    target.write(json.dumps([tags,shape],ensure_ascii=False,separators=(',',':'))+'\n')
                valid=False

if __name__=='__main__':
    read(Path(sys.argv[1]), Path(sys.argv[2]))
