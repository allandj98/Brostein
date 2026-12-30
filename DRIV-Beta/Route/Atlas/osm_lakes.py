"""Produce large lake rings crossing the limits of clipped OSM extracts.

Usage: python osm_lakes.py ostlandet.osm.pbf --extractor path/to/osm_extract.py
This reads the same OSM source, without storing the rest of the region.
"""
from pathlib import Path
import argparse, json, sys
import numpy as np


def read_lakes(source, osm, out):
    wanted = {5301: 'Mjøsa', 16708560: 'Øyeren'}
    relations, ways, nodes, way_ids, files = {}, {}, {}, set(), []
    with source.open('rb') as stream:
        # Block lengths are prefixed, so even the initial index pass is cheap.
        while size := stream.read(4):
            start = stream.tell()-4
            header = dict(osm.fields(stream.read(int.from_bytes(size, 'big'))))
            stream.seek(header[3], 1)
            if header[1] == b'OSMData':
                files.append(start)
        def blocks(kind):
            # Regional Geofabrik extracts are sorted by node, way and relation.
            lo, hi = 0, len(files)
            while lo < hi:
                mid = (lo + hi)//2
                stream.seek(files[mid])
                group = next(osm.blocks(stream))[0]
                if next(osm.fields(group))[0] < kind:
                    lo = mid+1
                else:
                    hi = mid
            if lo == len(files):
                return
            stream.seek(files[lo])
            for block in osm.blocks(stream):
                if next(osm.fields(block[0]))[0] > kind:
                    return
                yield block

        for group, items, *_ in blocks(4):
            for kind, raw in osm.fields(group):
                if raw[0] != 8:
                    continue
                rid, _ = osm.uint(raw, 1)
                if rid not in wanted:
                    continue
                msg = dict(osm.fields(raw))
                strings = osm.strings(items)
                members = [i for i,r,m in zip(osm.deltas(msg[9]),osm.uints(msg[8]),osm.uints(msg[10]))
                           if m == 1 and strings[r] == 'outer']
                print('Relation',rid,len(members),'outer ways',flush=True)
                relations[rid] = members
                way_ids.update(members)
        if not way_ids:
            raise RuntimeError('No lake relations present')
        for group, *_ in blocks(3):
            for kind, raw in osm.fields(group):
                if kind != 3 or raw[0] != 8:
                    continue
                wid, _ = osm.uint(raw,1)
                if wid in way_ids:
                    ways[wid] = list(osm.deltas(dict(osm.fields(raw))[8]))
        needed = np.array(sorted({v for ids in ways.values() for v in ids}),dtype=np.int64)
        print('Ways',len(ways),'needed points',len(needed),flush=True)
        for group, _, scale, x0, y0 in blocks(2):
            for kind, raw in osm.fields(group):
                if kind != 2:
                    continue
                msg = dict(osm.fields(raw))
                ids = osm.dense_deltas(msg[1])
                a,b = np.searchsorted(needed,[ids[0],ids[-1]+1])
                if a == b:
                    continue
                ix = np.searchsorted(ids,needed[a:b])
                ix = ix[ids[ix]==needed[a:b]]
                if not len(ix):
                    continue
                lat = (osm.dense_deltas(msg[8])[ix]*scale+y0)/1e9
                lon = (osm.dense_deltas(msg[9])[ix]*scale+x0)/1e9
                nodes.update(zip(ids[ix].tolist(),zip(lon.tolist(),lat.tolist())))
    with out.open('w',encoding='utf8') as f:
        for rid, members in relations.items():
            rings = list(osm.connect([ways[i][:] for i in members if i in ways]))
            print('Ring sizes',rid,[len(z) for z in rings],flush=True)
            for ids in rings:
                if len(ids) < 100:
                    continue
                json.dump([rid,wanted[rid],[nodes[v] for v in ids]], f,
                          ensure_ascii=False,separators=(',',':'))
                f.write('\n')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source',type=Path)
    cli.add_argument('--extractor',type=Path,default=Path(__file__).resolve().parents[1]/'HamarSpania'/'osm_extract.py')
    cli.add_argument('--output',type=Path,default=Path('osm_lakes.jsonl'))
    args = cli.parse_args()
    sys.path.insert(0,str(args.extractor.parent))
    import osm_extract
    read_lakes(args.source,osm_extract,args.output)
