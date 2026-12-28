"""Pack the generated DRV1 / DRN1 clips into a shared indexed rig for DRIV.
Usage: python pack.py <export folder>. Requires numpy only for rebuilding.
"""
from pathlib import Path
import numpy as np
import struct,sys,shutil
src=Path(sys.argv[1])
root=Path(__file__).resolve().parent.parent
V,F=122874,32
body=118650
seq=[]
for name in ['rider','stand']:
    raw=(src/(name+'.drv')).read_bytes()
    assert struct.unpack_from('<4sII',raw)==(b'DRV1',V,F)
    colors=np.frombuffer(raw,'u1',count=3*V,offset=12).reshape(V,3)
    if name=='rider':palette=colors.copy()
    xyz=np.frombuffer(raw,'u1',offset=12+3*V).reshape(F,V,6)
    normals=(src/(name+'.drn')).read_bytes()
    assert struct.unpack_from('<4sII',normals)==(b'DRN1',V,F)
    seq.append(np.concatenate([xyz,np.frombuffer(normals,'u1',offset=12).reshape(F,V,3)],axis=2))
motion=np.concatenate(seq)
uv=np.zeros((V,2),dtype='<f')
uv[body:]=np.fromfile(src/'jersey.uv',dtype='<f').reshape(-1,2)
# Vertices are shared only when their attributes match at every instant,
# including both ends of the transition. Respect hard edges and UV seams.
attr=np.concatenate([motion.transpose(1,0,2).reshape(V,-1),palette,uv.view('u1')],axis=1)
def merge(l,r):
    a=np.ascontiguousarray(attr[l:r]); b=a.view(np.dtype(('V',a.shape[1]))).ravel()
    _,keep,remap=np.unique(b,return_index=True,return_inverse=True)
    return keep+l,remap.ravel()
count=0
cuts=[]
ix=[]
lookup=[]
for l,r in [(0,16674),(16674,33348),(33348,body),(body,V)]:
    keep,remap=merge(l,r)
    ix.append(remap+count)
    lookup.append(keep)
    count+=len(keep)
    cuts.append(count)
idx=np.concatenate(ix).astype('<u4')
selection=np.concatenate(lookup)
assert np.array_equal(attr[selection[idx]],attr)
target=root/'Content/DrivData/rider.drv'
with target.open('wb') as f:
    f.write(struct.pack('<4s7I',b'DRV2',F,count,len(idx),*cuts[:3],body))
    f.write(palette[selection].tobytes())
    f.write(uv[selection[cuts[2]:]].tobytes())
    f.write(idx.tobytes())
    f.write(motion[:,selection,:].tobytes())
shutil.copyfile(src/'T_DrivJersey.tga',root/'Art/T_DrivJersey.tga')
print('DRV2',F,count,len(idx),cuts,body,'bytes',target.stat().st_size)
