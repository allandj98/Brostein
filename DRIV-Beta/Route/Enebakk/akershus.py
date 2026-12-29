"""Read the dense, zlib-compressed OpenStreetMap France county extract.

Only outlines, land cover and named boarding points in the east of the
route are kept. No user, address or edit history is written to the cache.
"""
import json
import sys
import zlib
from pathlib import Path

import numpy as np


def varint(data, i):
    value = 0
    for shift in range(0, 70, 7):
        n = data[i]
        i += 1
        value |= (n & 127) << shift
        if n < 128:
            return value, i
    raise ValueError('Invalid PBF varint')


def fields(data):
    i = 0
    while i < len(data):
        tag, i = varint(data, i)
        n, i = varint(data, i)
        if tag & 7 == 2:
            n, i = data[i:i+n], i+n
        elif tag & 7:
            raise ValueError('Unsupported PBF field')
        yield tag >> 3, n


def numbers(data):
    i = 0
    while i < len(data):
        n, i = varint(data, i)
        yield n


def deltas(data):
    total = 0
    for n in numbers(data):
        total += (n >> 1) ^ -(n & 1)
        yield total


def groups(stream):
    while prefix := stream.read(4):
        header = dict(fields(stream.read(int.from_bytes(prefix, 'big'))))
        blob = dict(fields(stream.read(header[3])))
        if header[1] != b'OSMData':
            continue
        data = zlib.decompress(blob[3]) if 3 in blob else blob[1]
        parts = list(fields(data))
        meta = dict(parts)
        strings = [s.decode('utf8') for k, s in fields(meta[1]) if k == 1]
        for tag, group in parts:
            if tag == 2:
                yield strings, meta, fields(group)


def stops(dense, ids, strings, nodes):
    # Packed key/value pairs end with a zero for each dense node.
    if 10 not in dense or not ('bus_stop' in strings or 'platform' in strings):
        return
    keys = numbers(dense[10])
    for ident in ids:
        tags = {}
        while key := next(keys):
            tags[strings[key]] = strings[next(keys)]
        if ident in nodes and ('bus_stop' == tags.get('highway') or tags.get('public_transport') == 'platform'):
            yield 'N' + str(ident), tags, [nodes[ident]]


def objects(stream):
    nodes = {}
    for strings, meta, group in groups(stream):
        for kind, message in group:
            if kind == 2:
                dense = dict(fields(message))
                scale = meta.get(17, 100) * 1e-9
                lon = np.fromiter(deltas(dense[9]), float)*scale + meta.get(20, 0)*1e-9
                lat = np.fromiter(deltas(dense[8]), float)*scale + meta.get(19, 0)*1e-9
                mask = (lon > 10.91) & (lon < 11.24) & (lat > 59.68) & (lat < 59.90)
                if mask.any():
                    ids = np.fromiter(deltas(dense[1]), np.int64)
                    nodes.update(zip(ids[mask].tolist(), zip(lon[mask].tolist(), lat[mask].tolist())))
                    yield from stops(dense, ids, strings, nodes)
            elif kind == 3:
                way = dict(fields(message))
                if 2 not in way or 8 not in way:
                    continue
                tags = {strings[i]: strings[j] for i, j in zip(numbers(way[2]), numbers(way[3]))}
                if not tags.keys() & {'building', 'landuse', 'natural', 'public_transport'}:
                    continue
                try:
                    points = [nodes[n] for n in deltas(way[8])]
                except KeyError:  # outline crosses the extract boundary
                    continue
                if points:
                    yield 'W' + str(way[1]), tags, points


def extract(path, cache):
    with Path(path).open('rb') as stream, Path(cache).open('w', encoding='utf8') as out:
        for ref, tags, points in objects(stream):
            if tags.get('highway') == 'bus_stop' or tags.get('public_transport') == 'platform':
                keys = ('highway', 'public_transport', 'bus', 'railway', 'name', 'shelter')
            else:
                keys = ('building', 'building:levels', 'height', 'natural', 'landuse')
            keep = {k: tags[k] for k in keys if k in tags}
            print(json.dumps([ref, keep, points], ensure_ascii=False), file=out)


if __name__ == '__main__':
    extract(*sys.argv[1:])
