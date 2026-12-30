"""Bake route-local, offline maps for the DRIV Unreal HUD. See README.md."""
from collections import defaultdict
from pathlib import Path
import argparse
import math
import struct
import zlib

import numpy as np
from PIL import Image, ImageDraw

# Layer order matters: paved areas and footprints go on top of land use.
FILL = dict(sea='#82c9ed', land='#e9ecdf', forest='#95c5a2', field='#dce4ac',
            urban='#e9e7e1', industrial='#ddd9dd', park='#b7daac', sand='#f5e4b6',
            water='#82c9ed', sport='#83c5aa', parking='#d2d5d9', building='#b3b7ba')
# Pen width in supersampled pixels (near, far) and inner stroke
STROKE = dict(contour=(2,0,'#c3cbb7'),river=(3,2,'#75bde3'), path=(2,0,'#bcad90'),rail=(4,2,'#9a9ca4'),
              street=(7,2,'#ffffff'),main=(11,4,'#fffcef'),highway=(13,6,'#ffd686'))
LABEL = ('place','lake','poi','roadname')
ROUTES = dict(
    oslo='tryvann tryvann-tarn ring3 maridalen sorkedalen grefsen ekeberg enebakk dawn-patrol oslo-3-kings oslo-3-kings-retur oslo-spesial oslo-spesial-retur oslo-free',
    kong='kongsveien', hamar='hamar-gasbu hamar-tangen', torrox='torrox-competa torrox-frigiliana torrox-gran-vuelta',
    kopparen='kopparen', lyse='lysebotn', track='')
SIZE = 512
PAD = 16

class Map:
    def __init__(self, name, paths):
        self.name = name
        self.spans = (200,800) if name=='track' else (800,6400)
        self.tiles = {}
        # Store a one-tile border around the corridor for turns and lateral lane offsets.
        for p in paths:
            for level, span in enumerate(self.spans):
                for x,y in set(map(tuple, np.floor(p[::10,:2]/span).astype(int))):
                    for i in range(x-1,x+2):
                        for j in range(y-1,y+2):
                            self.tiles.setdefault((level,i,j),defaultdict(list))

    def emit(self, kind, points, name=''):
        pts = [(float(p[0]),float(p[1])) for p in points]
        if not pts:
            return
        if kind in LABEL:
            x,y = pts[0]
            title = ' '.join(name.split())
            if not 1 < len(title) <= 29:
                return
            for level, span in enumerate(self.spans):
                if level and kind in ('poi','roadname'):
                    continue
                tile = self.tiles.get((level,math.floor(x/span),math.floor(y/span)))
                if tile is not None:
                    tile['names'].append((LABEL.index(kind),round(x,1),round(y,1),title))
            return
        if kind not in FILL and kind not in STROKE:
            raise ValueError(kind)
        if len(pts) < (3 if kind in FILL else 2):
            return
        xx,yy = zip(*pts)
        left,right,bottom,top = min(xx),max(xx),min(yy),max(yy)
        if not all(map(math.isfinite,(left,right,bottom,top))):
            raise ValueError('Nonfinite coordinates')
        for level, span in enumerate(self.spans):
            if level and ((kind in ('building','parking','sport') and max(right-left,top-bottom)<38) or kind in ('path','contour')):
                continue
            margin = span*PAD/(2*SIZE)
            for i in range(math.floor((left-margin)/span),math.floor((right+margin)/span)+1):
                for j in range(math.floor((bottom-margin)/span),math.floor((top+margin)/span)+1):
                    tile = self.tiles.get((level,i,j))
                    if tile is not None:
                        tile[kind].append(pts)

    def render(self, key):
        level,i,j = key
        groups = self.tiles[key]
        scale = (SIZE*2)/self.spans[level]
        side = SIZE*2+2*PAD
        base = '#e9ecdf'
        if self.name == 'torrox':
            base = '#ebe4cc'
        image = Image.new('RGB',(side,side),base)
        draw = ImageDraw.Draw(image)
        def pixels(pts):
            return [(round(y*scale)-SIZE*2*j+PAD,(i+1)*SIZE*2+PAD-round(x*scale)) for x,y in pts]
        for kind,color in FILL.items():
            for pts in groups.get(kind,()):
                draw.polygon(pixels(pts),fill=color)
        lines = {}
        for kind,style in STROKE.items():
            width = style[level]
            if not width:
                continue
            lines[kind] = [pixels(p) for p in groups.get(kind,())]
            if kind in ('main','highway','street'):
                for line in lines[kind]:
                    draw.line(line,'#acb2b5' if kind!='highway' else '#d3a05a',
                              width+(2 if level else 3),joint='curve')
        for kind,paths in lines.items():
            for line in paths:
                draw.line(line,STROKE[kind][2],STROKE[kind][level],joint='curve')
        image = image.crop((PAD,PAD,side-PAD,side-PAD)).resize((SIZE,SIZE), Image.Resampling.BOX)
        raw = image.convert('RGBA').tobytes('raw','BGRA')
        return zlib.compress(raw,4)

    def save(self, target):
        total_labels = 0
        with target.with_suffix('.tmp').open('wb') as out:
            out.write(struct.pack('<4siii', b'DMA1',len(self.tiles),*self.spans))
            for key in sorted(self.tiles):
                data = self.render(key)
                names = sorted(set(self.tiles[key].get('names',())))[:2500]
                total_labels += len(names)
                text = ''.join(f'{k}\t{x}\t{y}\t{n}\n' for k,x,y,n in names).encode('utf8')
                out.write(struct.pack('<iiiii', *key,len(data),len(text)))
                out.write(data)
                out.write(text)
                self.tiles[key].clear()
        target.with_suffix('.tmp').replace(target)
        print(target.name,len(self.tiles),'tiles,',total_labels,'names,', target.stat().st_size,'bytes',flush=True)

def generate(key, roads, output):
    if key=='gasbu':
        import gasbu
        make = gasbu.build
    elif key.startswith('torrox-'):
        import legacy
        def make(source, emit):
            legacy.build(source,emit,key)
    elif key in ('oslo','kong','torrox'):
        import osm
        make = {'oslo':osm.build_oslo,'kong':osm.build_kongsveien,'torrox':osm.build_spain}[key]
    elif key in ('lyse','kopparen'):
        import fjell
        make = fjell.build_lyse if key=='lyse' else fjell.build_kopparen
    else:
        import hamar
        make = hamar.build_track if key=='track' else hamar.build
    files = roads.parents[2]/'DRIV-Kongsveien'/'Content'/'DrivData' if key=='kong' else roads
    names = 'hamar-gasbu' if key=='gasbu' else key if key.startswith('torrox-') else ROUTES[key]
    paths = [np.loadtxt(files/(name+'.csv'),delimiter=',',usecols=(0,1)) for name in names.split()]
    if key=='oslo':
        # TryvannTop.inl adds both tower lanes relative to the old summit.
        paths[1] += paths[0][-1]
    atlas = Map(key,paths or [np.array([[0,0]])])
    print('Reading',key,len(atlas.tiles),'tiles',flush=True)
    make(roads,atlas.emit)
    if key=='oslo':
        for lane in np.split(paths[1],2):
            atlas.emit('street',lane)
        atlas.emit('poi',[paths[1][-1]],'Tryvannst\u00e5rnet')
    # Include the road in the modelled scenes. Short overlapping sections bound
    # their spatial index, even on routes with many switchbacks.
    if key in ('hamar','lyse','kopparen') or key.startswith('torrox-'):
        for path in paths:
            for start in range(0,len(path),180):
                atlas.emit('main',path[start:start+181:2])
    print('Rendering',key,flush=True)
    atlas.save(output/(key+'.dmap'))

if __name__=='__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('maps', nargs='*', default=list(ROUTES))
    ap.add_argument('--roads',type=Path,default=Path(__file__).resolve().parents[2]/'Content'/'DrivData')
    ap.add_argument('--output',type=Path,default=Path(__file__).resolve().parent/'Maps')
    opts = ap.parse_args()
    opts.output.mkdir(parents=True,exist_ok=True)
    for key in opts.maps:
        if key=='torrox' and np.linalg.norm(np.loadtxt(opts.roads/'torrox-frigiliana.csv',delimiter=',',max_rows=1)[:2])<1.:
            for course in ROUTES[key].split():
                generate(course,opts.roads.resolve(),opts.output)
        else:
            generate(key,opts.roads.resolve(),opts.output)
