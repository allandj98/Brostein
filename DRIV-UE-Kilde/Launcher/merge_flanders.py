"""Integrate the Belgian circuits in a separate, unsigned Windows staging directory.

Use a copy of the verified previous build without .release. Sign catalog.json
again and create a fresh release after adding the game and service binaries.
"""
from pathlib import Path
from datetime import date
import argparse, hashlib, json, shutil
from pack import FLANDERS, RIDE, ROAD, geometry

ROOT = Path(__file__).resolve().parents[2]
LENGTHS = {'rvvblue':80400, 'rvvyellow':102000, 'rvvred':115800}


def merge(slot, data, photos=None, atlas=None, sequence=2):
    if (slot/'.release').exists() or slot.parent.name=='DRIV-Spill':
        raise ValueError('Build a separate candidate first')
    source = slot/'catalog.json'
    meta = json.loads(source.read_bytes())
    if meta.get('schema')!=1 or meta['platform']!='windows-x64':
        raise ValueError('Not a Windows DRIV 4 catalogue')
    existing = [r for r in meta['routes'] if r['id'] in FLANDERS]
    if sequence < meta['sequence'] or (not existing and sequence==meta['sequence']):
        raise ValueError('Choose a new sequence above the previous signed catalog')
    old_ids = {name for row in existing for name in row['depends']}
    routes = [r for r in meta['routes'] if r['id'] not in FLANDERS]
    if any(old_ids.intersection(row['depends']) for row in routes):
        raise ValueError('Cannot replace dependencies needed by other routes')
    packages = {p['id']:p for p in meta['packages'] if p['id'] not in old_ids}
    seed = slot/'Seed'
    seed.mkdir(exist_ok=True)
    def asset(rel, file):
        raw = file.read_bytes()
        if not raw:
            raise ValueError('Empty asset: '+str(file))
        sha = hashlib.sha256(raw).hexdigest()
        dest = seed/sha
        if not dest.exists():
            dest.write_bytes(raw)
        if hashlib.sha256(dest.read_bytes()).hexdigest()!=sha:
            raise IOError('Invalid seed: '+str(dest))
        key = rel.lower().replace('/','.')
        if key in packages:
            raise ValueError('Duplicate asset: '+key)
        packages[key] = dict(id=key, version=sha[:16], size=len(raw), path=rel, sha256=sha)
        return key
    common = [asset('Maps/belgia.dmap',atlas)] if atlas else []
    service = slot/'Service'
    profile = service/'DRIV-Beta/Content/DrivData'
    gallery = slot/RIDE/'RoutePhotos'
    gallery.mkdir(parents=True,exist_ok=True)
    for key,title in FLANDERS.items():
        csv = key+'.csv'
        deps = [asset(ROAD+name,data/name) for name in (csv,key+'.be')]+common
        if (data/csv).resolve() != (profile/csv).resolve():
            shutil.copyfile(data/csv,profile/csv)
        if photos:
            for i in (1,2):
                name = key+'-'+str(i)+'.jpg'
                raw = (photos/name).read_bytes()
                if not raw.startswith(bytes((255,216))) or len(raw)>600000:
                    raise ValueError('Invalid route image '+name)
                (gallery/name).write_bytes(raw)
        line = geometry(key,service)
        if round(line['km']*1000)!=LENGTHS[key] or not 0<line['ascent']<5000:
            raise ValueError('Unexpected distance or ascent for '+key)
        routes.append(dict(id=key,title=title,country='Belgia',region='Vlaanderen',depends=deps,
                           step=0,updated=str(date.today()),**line))
        print(key,line['km'],line['ascent'],deps)
    meta.update(version='0.4.5.0',minGame='0.4.5.0',sequence=sequence,routes=routes,packages=list(packages.values()))
    output = source.with_suffix('.new')
    output.write_text(json.dumps(meta,ensure_ascii=False,separators=(',',':'),allow_nan=False),encoding='utf8')
    output.replace(source)
    (slot/'Versjon.txt').write_text('DRIV 0.4.5 · Windows x64 · Unreal Engine 5.9 · Ronde van Vlaanderen'+chr(10),encoding='utf8')
    print('Staged',len(routes),'routes. Sign the new catalog.json before packaging.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('slot',type=Path)
    parser.add_argument('--data',type=Path,default=ROOT/'DRIV-Beta/Content/DrivData')
    parser.add_argument('--photos',type=Path)
    parser.add_argument('--map',dest='atlas',type=Path)
    parser.add_argument('--sequence',type=int,default=2)
    args=parser.parse_args()
    if args.atlas is None:
        default=ROOT/'DRIV-Beta/Route/Atlas/Maps/belgia.dmap'
        if default.exists():args.atlas=default
    merge(args.slot.resolve(),args.data,args.photos,args.atlas,args.sequence)
