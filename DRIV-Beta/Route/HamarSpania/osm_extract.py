"""Offline OSM extract for DRIV. No network, credentials, or proprietary sources.

python osm_extract.py andalucia-latest.osm.pbf -o osm.jsonl
Coordinates and --bounds are WGS84, longitude then latitude.
Each JSON line is [feature ID, tags, coordinates, referenced node IDs].
R123.0 denotes a multipolygon ring. An 'inner' tag denotes a hole.
At the outer margin, truncated ways have additional suffixes and are open.
Adapted from the Oslo route importer in DRIV-Beta/Route/Enebakk/akershus.py.
Map data © OpenStreetMap contributors, ODbL (https://www.openstreetmap.org/copyright).
"""
import argparse
from collections import Counter, deque
from concurrent.futures import ProcessPoolExecutor
import gzip
from itertools import groupby
import json
import math
from pathlib import Path
import time
from xml.etree import ElementTree as ET
import zlib
import numpy as np

BASE = Path(__file__).resolve().parent
BOUNDS = (-4.13, 36.70, -3.78, 36.92)

FEATURES = set("""highway cycleway railway public_transport aeroway waterway water wetland
    bridge tunnel natural landuse landcover barrier building building:part leisure tourism
    amenity man_made historic emergency artwork_type sport shop place power traffic_sign
    junction entrance craft office aerialway coastline geologic boundary ruins
    attraction memorial traffic_calming tower:type religion""".split())
KEYS = FEATURES | set("""name name:es name:en short_name alt_name official_name ref int_ref nat_ref
    old_ref height min_height building:levels building:min_level levels building:colour
    building:material building:height building:architecture building:use roof:shape roof:colour
    roof:height roof:levels roof:material roof:orientation roof:direction colour material
    type destination destination:ref destination:forward destination:backward
    destination:lanes destination:street destination:lanes:forward destination:lanes:backward
    destination:ref:lanes exit_to maxspeed maxspeed:forward maxspeed:backward incline maxheight
    lanes lanes:forward lanes:backward turn:lanes turn:lanes:forward turn:lanes:backward
    width oneway oneway:bicycle oneway:vehicle access access:conditional foot bicycle bicycle:conditional
    bicycle:forward bicycle:backward bicycle:lanes bicycle_road motor_vehicle vehicle segregated
    cycleway:left cycleway:right cycleway:both surface tracktype service route bridge:structure
    tunnel:name covered cutting embankment ford layer area lit crossing direction shoulder
    sidewalk sidewalk:left sidewalk:right sidewalk:both junction:ref destination:ref:forward
    destination:ref:backward traffic_sign:forward traffic_sign:backward distance ncn_ref
    rcn_ref lcn_ref bus shelter railway:station_category railway:signal:direction ele
    denomination genus leaf_type leaf_cycle trees crop fountain brand cuisine parking
    information tower:type tower:construction castle_type smoothness bridge:name""".split())

def uint(b, i):
    v = b[i]
    if v < 128:
        return v, i + 1
    value = v & 127
    for shift in range(7, 70, 7):
        i += 1
        v = b[i]
        value |= (v & 127) << shift
        if v < 128:
            return value, i+1
    raise ValueError('Invalid varint')

def fields(b):
    i = 0
    while i < len(b):
        k = b[i]
        if k < 128:
            i += 1
        else:
            k, i = uint(b, i)
        wire = k & 7
        if wire < 3 and wire != 1:
            v = b[i]
            if v < 128:
                i += 1
            else:
                v, i = uint(b, i)
            if wire == 2:
                v, i = b[i:i+v], i+v
            yield k >> 3, v
        elif wire == 1:
            i += 8
        elif wire == 5:
            i += 4
        else:
            raise ValueError('Invalid wire type')

def uints(b):
    v = shift = 0
    for x in b:
        if x < 128:
            yield v | (x << shift)
            v = shift = 0
        else:
            v |= (x & 127) << shift
            shift += 7

def zigzag(n):
    return (n >> 1) ^ -(n & 1)

def deltas(b):
    t = 0
    for n in uints(b):
        t += (n >> 1) ^ -(n & 1)
        yield t

def dense_deltas(data):
    # Fast vector decoding for delta-packed lat, lon and node IDs.
    b = np.frombuffer(data, dtype=np.uint8)
    ends = np.flatnonzero(b < 128)
    idx = np.empty_like(ends)
    idx[0] = 0
    idx[1:] = ends[:-1] + 1
    n = (b[idx] & 127).astype(np.int64)
    w = ends - idx
    for k in range(1, int(w.max()) + 1):
        mask = np.flatnonzero(w >= k)
        n[mask] |= ((b[idx[mask] + k] & 127).astype(np.int64) << (7*k))
    return np.cumsum((n >> 1) ^ -(n & 1))

def signed(n):
    return n if n < 1 << 63 else n - (1 << 64)

def decode_tags(table, message):
    if 2 not in message or 3 not in message:
        return {}
    return {table[i]: table[j] for i, j in zip(uints(message[2]), uints(message[3])) if table[i] in KEYS}

def blocks(f):
    while size := f.read(4):
        count = int.from_bytes(size, 'big')
        if count < 1 or count > 65536:
            raise ValueError('Invalid PBF header')
        h = dict(fields(f.read(count)))
        if not 0 < h[3] <= 32 * 1024 * 1024:
            raise ValueError('Invalid PBF block length')
        blob = f.read(h[3])
        if h[1] != b'OSMData':
            continue
        b = dict(fields(blob))
        raw = zlib.decompress(b[3]) if 3 in b else b[1]
        parts = list(fields(raw))
        meta = dict(parts)
        scale = meta.get(17, 100)
        x0, y0 = signed(meta.get(20, 0)), signed(meta.get(19, 0))
        for kind, group in parts:
            if kind == 2:
                yield group, meta[1], scale, x0, y0

def strings(raw):
    return [v.decode('utf-8', errors='replace') for k,v in fields(raw) if k == 1]

def worker_nodes(ids):
    global _worker_nodes
    _worker_nodes = frozenset(ids)

def way_block(group, txt):
    # Decode only ways touching the local node set. Retain untagged ways too,
    # since their geometry may be referenced by a later multipolygon.
    table = None
    found = []
    for kind, raw in fields(group):
        msg = dict(fields(raw))
        if kind != 3:
            raise ValueError('PBF has mixed types in one group')
        if 8 not in msg:
            continue
        ids = list(deltas(msg[8]))
        if not _worker_nodes.isdisjoint(ids):
            if table is None:
                table = strings(txt)
            found.append((msg[1], ids, decode_tags(table, msg)))
    return found

def connect(paths):
    # Join only touching endpoints, allowing reversed ring members.
    while paths:
        p = paths.pop()
        while p[0] != p[-1]:
            for i, w in enumerate(paths):
                if p[-1] == w[0]:
                    p += w[1:]
                elif p[-1] == w[-1]:
                    p += w[-2::-1]
                elif p[0] == w[-1]:
                    p = w[:-1] + p
                elif p[0] == w[0]:
                    p = w[:0:-1] + p
                else:
                    continue
                paths.pop(i)
                break
            else:
                break
        if len(p)>3 and p[0] == p[-1]:
            yield p

class Extract:
    def __init__(self, bounds, padding, outfile):
        x,y,e,n = bounds
        dx = padding / (111.32*math.cos(math.radians((y+n)*.5)))
        dy = padding / 111.1
        self.box = [x-dx, y-dy, e+dx, n+dy]
        self.nodes = {}
        self.ways = {}
        self.counts = Counter()
        self.out = outfile

    def emit(self, ref, tags, ids):
        if not tags.keys() & FEATURES:
            return
        tags = {k:v for k,v in tags.items() if k in KEYS or k == 'inner'}
        data = [ref, tags, [self.nodes[i] for i in ids], ids]
        self.out.write(json.dumps(data, ensure_ascii=False, separators=(',',':'))+'\n')
        self.counts[ref[0]] += 1
        self.counts.update(tags.keys() & FEATURES)
        if tags.get('natural') == 'coastline':
            self.counts['coastline'] += 1

    def node(self, ident, x, y, tags):
        l,b,r,t = self.box
        if l <= x <= r and b <= y <= t:
            self.nodes[ident] = (x, y)
            if tags:
                self.emit('N'+str(ident), tags, [ident])

    def way(self, ident, ids, tags):
        nodes = self.nodes
        if not any(i in nodes for i in ids):
            return
        if all(i in nodes for i in ids):
            self.ways[ident] = ids
            if tags:
                self.emit('W'+str(ident), tags, ids)
        elif tags:
            k = 0
            for inside, path in groupby(ids, nodes.__contains__):
                if inside:
                    p = list(path)
                    if len(p)>1:
                        self.emit(f'W{ident}.{k}', tags, p)
                        k += 1

    def relation(self, ident, tags, members):
        if tags.get('type') != 'multipolygon' or not tags.keys() & FEATURES:
            return
        k = 0
        for hole in (False, True):
            paths = [self.ways[i][:] for i, role in members if (role == 'inner') == hole and i in self.ways]
            for p in connect(paths):
                self.emit(f'R{ident}.{k}', dict(tags, inner='yes') if hole else tags, p)
                k += 1

    def pbf(self, f, jobs=1):
        pending = deque()
        pool = None
        def commit():
            for ident, ids, tags in pending.popleft().result():
                self.way(ident, ids, tags)
        def ordered():
            nonlocal pool
            for part in blocks(f):
                group, txt = part[:2]
                if jobs > 1 and group and group[0] == 26:
                    if pool is None:
                        print('Reading ways with',jobs,'workers / retained',len(self.nodes),'nodes',flush=True)
                        pool = ProcessPoolExecutor(max_workers=jobs, initializer=worker_nodes,
                                                   initargs=(tuple(self.nodes),))
                    pending.append(pool.submit(way_block,group,txt))
                    if len(pending) >= 2*jobs:
                        commit()
                else:
                    while pending:
                        commit()
                    yield part
            while pending:
                commit()
        try:
            self._groups(f, ordered())
        finally:
            if pool is not None:
                pool.shutdown()

    def _groups(self, f, parts):
        l,b,r,t = self.box
        l,b,r,t = l*1e9, b*1e9, r*1e9, t*1e9
        prev = 0
        for group, txt, scale, x0, y0 in parts:
            table = None
            for kind, raw in fields(group):
                if kind != prev:
                    print('Reading', {1:'nodes',2:'dense nodes',3:'ways',4:'relations'}.get(kind,kind),
                          'at', f.tell()//1000000, 'MB / retained', len(self.nodes), 'nodes,',
                          len(self.ways), 'ways', flush=True)
                    prev = kind
                msg = dict(fields(raw))
                if kind == 2:
                    lat = dense_deltas(msg[8])*scale+y0
                    iy = (lat >= b) & (lat <= t)
                    if not iy.any():
                        continue
                    lon = dense_deltas(msg[9])*scale+x0
                    idx = np.flatnonzero((lon>=l) & (lon<=r) & iy)
                    if not len(idx):
                        continue
                    ids = dense_deltas(msg[1])[idx].tolist()
                    self.nodes.update(zip(ids, zip((lon[idx]/1e9).tolist(), (lat[idx]/1e9).tolist())))
                    if msg.get(10):
                        packed = msg[10].split(b'\x00')
                        has_tags = [(ident,packed[i]) for ident,i in zip(ids,idx) if packed[i]]
                        if has_tags and table is None:
                            table = strings(txt)
                        for ident, data in has_tags:
                            keys = uints(data)
                            tags = {table[k]:table[v] for k,v in zip(keys,keys) if table[k] in KEYS}
                            self.emit('N'+str(ident), tags, [ident])
                elif kind == 1:
                    x,y = zigzag(msg[9])*scale+x0, zigzag(msg[8])*scale+y0
                    if l <= x <= r and b <= y <= t:
                        if table is None:
                            table = strings(txt)
                        self.node(zigzag(msg[1]), x/1e9, y/1e9, decode_tags(table,msg))
                elif kind == 3 and 8 in msg:
                    ids = list(deltas(msg[8]))
                    if not any(i in self.nodes for i in ids):
                        continue
                    if table is None:
                        table = strings(txt)
                    self.way(msg[1], ids, decode_tags(table, msg))
                elif kind == 4 and 9 in msg:
                    if table is None:
                        table = strings(txt)
                    tags = decode_tags(table,msg)
                    if tags.get('type') == 'multipolygon':
                        members = [(i,table[j]) for i,j,m in zip(deltas(msg[9]),uints(msg[8]),uints(msg[10])) if m == 1]
                        self.relation(msg[1], tags, members)

    def xml(self, f):
        ctx = iter(ET.iterparse(f, events=('start','end')))
        _, root = next(ctx)
        for event, obj in ctx:
            if event != 'end' or obj.tag not in ('node','way','relation'):
                continue
            tags = {tag.get('k'):tag.get('v') for tag in obj.iterfind('tag')}
            ident = int(obj.get('id'))
            if obj.tag == 'node':
                self.node(ident,float(obj.get('lon')),float(obj.get('lat')),tags)
            elif obj.tag == 'way':
                self.way(ident,[int(n.get('ref')) for n in obj.iterfind('nd')],tags)
            else:
                members = [(int(m.get('ref')),m.get('role')) for m in obj.iterfind('member') if m.get('type')=='way']
                self.relation(ident,tags,members)
            obj.clear()
            root.clear()

    def overpass(self, f):
        elems = json.load(f)['elements']
        coord_ids = {}
        for obj in elems:
            if obj['type']=='node':
                self.node(obj['id'], obj['lon'], obj['lat'], obj.get('tags',{}))
                coord_ids[obj['lon'],obj['lat']] = obj['id']
        for obj in elems:
            if obj['type']!='way':
                continue
            ids = obj.get('nodes',[])
            if 'geometry' in obj:
                p = []
                for k,point in enumerate(obj['geometry']):
                    if point is None:
                        p.append(None)
                        continue
                    xy = point['lon'],point['lat']
                    idx = ids[k] if ids else coord_ids.setdefault(xy,-len(coord_ids)-1)
                    self.node(idx,*xy,{})
                    p.append(idx)
                ids = p
            self.way(obj['id'],ids,obj.get('tags',{}))
        for obj in elems:
            if obj['type']=='relation':
                members = [(m['ref'],m['role']) for m in obj['members'] if m['type']=='way']
                self.relation(obj['id'],obj.get('tags',{}),members)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('-o','--output', type=Path, default=BASE/'osm.jsonl')
    parser.add_argument('--bounds', type=float, nargs=4, default=BOUNDS)
    parser.add_argument('--padding', type=float, default=4., help='Extra context in km')
    parser.add_argument('--jobs', type=int, default=1, help='Way parser processes, e.g. 4 on a desktop')
    args=parser.parse_args()
    start=time.perf_counter()
    tmp=args.output.with_suffix('.jsonl.tmp')
    with tmp.open('w',encoding='utf-8',newline='\n') as out:
        ext=Extract(args.bounds,args.padding,out)
        print('Extracting box',ext.box,flush=True)
        with args.source.open('rb') as src:
            f = gzip.GzipFile(fileobj=src) if src.peek(2)[:2]==b'\x1f\x8b' else src
            prefix = f.peek(16).lstrip(b'\xef\xbb\xbf \r\n\t')[:1]
            if prefix == b'<':
                ext.xml(f)
            elif prefix == b'{':
                ext.overpass(f)
            else:
                ext.pbf(f,args.jobs)
    if not ext.counts:
        raise ValueError('No retained features. Check bounds.')
    tmp.replace(args.output)
    print('Done in %.2fs' % (time.perf_counter()-start), ext.counts)

if __name__=='__main__':
    main()
