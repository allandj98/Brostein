"""Check every atlas block and every ridden point against both projections."""
from pathlib import Path
import struct
import zlib
import argparse
import numpy as np
from atlas import ROUTES, SIZE


def audit(file, paths):
    blocks={}
    with file.open('rb') as f:
        magic,count,*spans=struct.unpack('<4siii',f.read(16))
        assert magic == b'DMA1'
        for _ in range(count):
            level,i,j,npix,ntext = struct.unpack('<iiiii',f.read(20))
            assert level in (0,1) and (level,i,j) not in blocks
            data=f.read(npix)
            assert len(zlib.decompress(data))==SIZE*SIZE*4
            blocks[level,i,j]=data
            labels=f.read(ntext).decode('utf8')
            for label in labels.splitlines():
                kind,x,y,name=label.split('\t')
                assert int(kind) in range(4) and name and abs(float(x))<120000 and abs(float(y))<120000
        assert not f.read()
    for level,span in enumerate(spans):
        width=(150,600)[level] if file.stem=='track' else (600,5000)[level]
        assert np.hypot(142,107)*width/284 < .495*span
        for route,line in paths.items():
            centers=np.floor(line/span+.5).astype(int)
            for x,y in set(map(tuple,centers)):
                for a,b in [(0,0),(0,-1),(-1,0),(-1,-1)]:
                    assert (level,x+a,y+b) in blocks,(route,level,x+a,y+b)
    print(file.name,count,'tiles OK;',sum(len(p) for p in paths.values()),'positions at both scales')

def run(folder,roads):
    for area,names in ROUTES.items():
        root = roads.parents[2]/'DRIV-Kongsveien'/'Content'/'DrivData' if area=='kong' else roads
        paths = {r:np.loadtxt(root/(r+'.csv'),delimiter=',',usecols=(0,1)) for r in names.split()}
        if area=='oslo':
            paths['tryvann-tarn'] += paths['tryvann'][-1]
        if area=='track':
            paths['track']=np.array([[-60,-30],[60,-30],[-60,30],[60,30]])
        if area=='torrox' and np.linalg.norm(paths['torrox-frigiliana'][0])<1.:
            for course,line in paths.items():
                audit(folder/(course+'.dmap'),{course:line})
        else:
            if area=='hamar' and np.linalg.norm(paths['hamar-gasbu'][0])>1.:
                audit(folder/'gasbu.dmap',{'hamar-gasbu':paths.pop('hamar-gasbu')})
            audit(folder/(area+'.dmap'),paths)

if __name__=='__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--roads',type=Path,default=Path(__file__).resolve().parents[2]/'Content'/'DrivData')
    ap.add_argument('--maps',type=Path,default=Path(__file__).resolve().parent/'Maps')
    opt=ap.parse_args()
    run(opt.maps,opt.roads.resolve())
