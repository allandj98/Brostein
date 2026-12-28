"""Pack the indexed companion rig into a separate DRV2 file.
Run python Motion/pack_lite.py Forhandsvisning/export-lite from the project
after running peloton-bake.mjs. Uses Python 3 without external dependencies.
"""
from pathlib import Path
import json
import math
import struct
import sys


def pack(src):
    info = json.loads((src/'peloton.json').read_text(encoding='utf-8'))
    fields = tuple(info[k] for k in ('frames','verts','indices','rear','front','shirt','split'))
    frames, verts, indices, rear, front, shirt, split = fields
    if not (16 <= frames <= 24 and 0 < rear < front < shirt < verts < 8500
            and 0 < split < indices and indices % 3 == split % 3 == 0):
        raise ValueError('Invalid companion mesh counts')

    def read(ext, size):
        buf = (src/('peloton.'+ext)).read_bytes()
        if len(buf) != size:
            raise ValueError('Wrong size of peloton.'+ext)
        return buf

    rgb = read('rgb', 3*verts)
    uv = read('uv', 8*(verts-shirt))
    faces = read('indices', 4*indices)
    samples = read('samples', 18*frames*verts)
    for u, v in struct.iter_unpack('<ff',uv):
        if not (math.isfinite(u) and math.isfinite(v) and 0 <= u <= 1 and 0 <= v <= 1):
            raise ValueError('Bad companion jersey UV')
    for i,(v,) in enumerate(struct.iter_unpack('<I',faces)):
        if v>=verts or (i<split)!=(v<shirt):
            raise ValueError('Bad companion triangle')
    # The decoder samples the first frame for rolling wheels and drives
    # each wheel angle independently from the pedalling frequency.
    block = 9*verts
    wheels = 9*front
    for f in range(2*frames):
        begin = block*f
        if samples[begin:begin+wheels] != samples[:wheels]:
            raise ValueError('Unexpected baked wheel rotation or chassis sway')
    if samples[:block*frames] == samples[block*frames:]:
        raise ValueError('Standing clip is missing')

    dest = Path(__file__).resolve().parent.parent/'Content/DrivData/peloton.drv'
    data = struct.pack('<4s7I',b'DRV2',*fields)+rgb+uv+faces+samples
    dest.write_bytes(data)
    print('Companion DRV2', verts, 'vertices,', indices//3, 'triangles,',
          frames, 'keys per pose,', len(data),'bytes')


if __name__ == '__main__':
    pack(Path(sys.argv[1]))
