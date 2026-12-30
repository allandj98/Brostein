"""Separate optional scenery from complete roads. Input can be .bin or .bin.gz."""
import argparse
import gzip
import struct
from pathlib import Path

# Mirrors HamarRoad.inl's material assignment. Pavement, shoulders, junctions
# and the near terrain stay with the road even if every network request fails.
ROAD = frozenset([
    0x47484C, 0x44454A, 0x434549, 0x55565A, 0xA49A87, 0xF0EAD6, 0xF6C746,
    0x204E7B, 0xE9ECDB, 0x65656A, 0x898886, 0x788D4E, 0x718840, 0x6E8944,
    0x75924A, 0x9DABA9, 0x596974, 0xC3B8AB,
])
GROUND = frozenset([0x799449, 0x607D4E, 0x839653, 0x779254, 0x426B78])
COURSES = {'hamar-gasbu': 253, 'hamar-tangen': 622, 'torrox-frigiliana': 192,
           'torrox-competa': 288, 'torrox-gran-vuelta': 427}

def read(path):
    return gzip.decompress(path.read_bytes()) if path.suffix == '.gz' else path.read_bytes()

def required(face, gasbu):
    colour = int.from_bytes(face[:3], 'little')
    if colour in ROAD:
        return True
    if colour not in GROUND:
        return False
    if not gasbu:
        return True
    # The Gasbu terrain exporter uses two coincident lattices. Keep the 8 m
    # sheet under the road, plus traffic islands. Only the 24 m skirt is optional.
    a, b, c = struct.unpack_from('<f8xf8xf', face, 4)
    return max(a, b, c) - min(a, b, c) < 23.9

def hamar(raw, count, gasbu):
    if raw[:8] != struct.pack('<4sI', b'HAM2', count):
        raise ValueError('Wrong HAM2 course')
    base, cells, p = bytearray(raw[:8]), [], 8
    for i in range(count):
        n, m = struct.unpack_from('<II', raw, p)
        p += 8
        if n > 65000 or m > 900 or p + 40*n + 24*m > len(raw):
            raise ValueError(f'Invalid HAM2 cell {i}')
        keep, extra = bytearray(), bytearray()
        for j in range(p, p + n*40, 40):
            triangle = raw[j:j+40]
            (keep if i >= count - 2 or required(triangle, gasbu) else extra).extend(triangle)
        p += n*40
        plants = raw[p:p + m*24]
        p += m*24
        if any(t >= 26 for t, in struct.iter_unpack('<I20x', plants)):
            raise ValueError('Unknown vegetation')
        # The view looks back two cells at the start. Include the wrap seam
        # once in the base so a first-time rider needs only detail group zero.
        near, far = (plants, b'') if i >= count - 2 else (b'', plants)
        base.extend(struct.pack('<II', len(keep)//40, len(near)//24) + keep + near)
        cells.append((extra, far))
    if p != len(raw):
        raise ValueError('Trailing bytes')
    return base, cells

def coast(raw, count, places):
    magic, start = (b'DPL2', 16) if places else (b'DVG1', 20)
    if raw[:8] != struct.pack('<4sI', magic, count):
        raise ValueError('Wrong Torrox course')
    table = struct.unpack_from(f'<{count+1}I', raw, start)
    if table[0] < start + 4*(count+1) or table[-1] != len(raw):
        raise ValueError('Invalid Torrox index')
    # Keep shell offsets stable; the detail records refer to those exact
    # byte offsets. Preserve the town skyline, distant trees and camp sign.
    base, cells = bytearray(raw[:table[0]]), []
    empty = bytes(12) if places else b''
    for i, (a, b) in enumerate(zip(table, table[1:])):
        if a > b or (places and b-a < 12) or (not places and ((b-a)%24 or b-a > 144*24)):
            raise ValueError(f'Invalid Torrox cell {i}')
        base.extend(raw[a:b] if i >= count-2 else empty)
        struct.pack_into('<I', base, start+4*(i+1), len(base))
        cells.append(b'' if i >= count-2 else raw[a:b])
    return base, cells

def split(source, destination):
    name = source.name.removesuffix('.gz').removesuffix('.bin')
    count = COURSES[name]
    destination.mkdir(parents=True, exist_ok=True)
    if name.startswith('hamar-'):
        core, cells = hamar(read(source), count, name == 'hamar-gasbu')
        (destination / (name + '.base')).write_bytes(core)
        kind = 1
    else:
        suffix = '.bin.gz' if source.suffix == '.gz' else '.bin'
        layers = []
        for layer in ['-places', '-green']:
            data = read(source.with_name(name + layer + suffix))
            core, rows = coast(data, count, layer == '-places')
            (destination / (name + layer + '.base')).write_bytes(core)
            layers.append(rows)
        cells = list(zip(*layers))
        kind = 2
    for first in range(0, count, 16):
        group = cells[first:first+16]
        with (destination / f'{name}.{first//16:03d}.dhd').open('wb') as f:
            f.write(struct.pack('<4sIII', b'DHD1', first, len(group), kind))
            for a, b in group:
                f.write(struct.pack('<II', len(a), len(b)))
                f.write(a)
                f.write(b)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    split(args.source, args.destination)
