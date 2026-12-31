"""Build an immutable HTTP origin and a thin Windows install from a verified portable build."""
from pathlib import Path
from datetime import date
from tempfile import TemporaryDirectory
import argparse, json, shutil, hashlib, math, sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Streaming'))
from split_hamar import split

RIDE = Path('Worlds/DRIV-Beta/DrivOslo/Content/Rides')
ROAD = 'Norge/DrivData/'
KONG = 'DRIV-Kongsveien/DrivData/'
FLANDERS = {'rvvblue':'Blue Loop','rvvyellow':'Yellow Loop','rvvred':'Red Loop'}
CALPE = {'calpecosta':'Calpe · La Fustera','calpevall':'Calpe · Vall de Pop','calperates':'Calpe · Coll de Rates'}
TITLES = {
 'ghettodromen':'Ghettodromen','tryvann':'Tryvann','kongsveien':'Kongsveien',
 'hamar-gasbu':'Gåsbubakken','hamar-tangen':'Tangenrunden','torrox-frigiliana':'Nerja og Frigiliana',
 'torrox-competa':'Algarrobo og Cómpeta','torrox-gran-vuelta':'Gran Vuelta',
 'sorkedalen':'Sørkedalen – Tryvann','maridalen':'Maridalen','ring3':'Gressbanen – Maridalen',
 'oslo-3-kings':'Oslo 3 kings','oslo-spesial':'Oslo spesial','dawn-patrol':'Oslo Dawn Patrol',
 'enebakk':'Enebakk Rundt','kopparen':'Kopparen','lysebotn-opp':'Lysebotn Opp',
 'lysebotn-sirdal':'Lysebotn – Sirdal','sirdal-lysebotn':'Sirdal – Lysebotn', **FLANDERS, **CALPE
}

def geometry(route,service):
    base=service/'DRIV-Beta/Content/DrivData'
    def read(name):
        return [list(map(float,line.split(',')[:3])) for line in (base/(name+'.csv')).read_text().splitlines() if line]
    if route=='ghettodromen':
        pts=[[45*math.cos(i*math.pi/50),23*math.sin(i*math.pi/50),0] for i in range(101)]
    elif 'lysebotn' in route:
        pts=read('lysebotn')
        if route=='sirdal-lysebotn':pts.reverse()
        if route=='lysebotn-opp':pts=pts[:3751]
    else:
        if route=='kongsveien':base=service/'DRIV-Kongsveien/Content/DrivData'
        pts=read(route)
        if route in ('tryvann','sorkedalen'):
            end=pts[-1]
            pts.extend([[a+b for a,b in zip(end,xyz)] for xyz in read('tryvann-tarn')[1:212]])
    gain=round(sum(max(0,b[2]-a[2]) for a,b in zip(pts,pts[1:])))
    line=[]
    for i in range(180):
        x,y,z=pts[round((len(pts)-1)*i/179)]
        if route in CALPE or route.startswith(('torrox-','hamar-')):x,y=y,x
        if route in FLANDERS:y=-y
        line.append([round(x),round(y),round(z,1)])
    return dict(km=.25 if route=='ghettodromen' else (len(pts)-1)*.002,ascent=gain,line=line)

def build(src,out,feed,temp,sequence,*,include_network=True):
    rides=src/RIDE
    roads=rides/ROAD
    feed.mkdir(parents=True,exist_ok=True)
    if out.exists(): raise FileExistsError(out)
    # Already assembled countries and their continuations are authoritative.
    # Preserve the signed feed byte for byte. Never reconstruct countries from IDs.
    if (src/'catalog.json').exists():
        raw=(src/'catalog.json').read_bytes()
        catalog=json.loads(raw)
        if catalog['sequence']!=sequence or not (src/'catalog.json.sig').is_file():
            raise ValueError('Use the signed source sequence and catalogue')
        if (src/'.mounted').exists() or (src/'.release').exists():
            raise ValueError('Use the verified, unmounted Stage folder')
        for item in catalog['packages']:
            key=item['sha256']
            if len(key)!=64 or any(c not in '0123456789abcdef' for c in key):
                raise ValueError('Invalid object ID')
            target=feed/key
            origin=next((x/key for x in (src/'Seed',src.parent/'DRIV-Rutepakker',src.parent/'Preview/DRIV-Rutepakker',feed) if (x/key).is_file()),None)
            if not origin or hashlib.sha256(origin.read_bytes()).hexdigest()!=key:
                raise ValueError('Missing verified package '+key)
            if not target.exists():shutil.copyfile(origin,target)
            elif hashlib.sha256(target.read_bytes()).hexdigest()!=key:
                raise ValueError('Bad existing object '+key)
        for name in ('catalog.json','catalog.json.sig'):
            if (feed/name).exists() and (feed/name).read_bytes()!=(src/name).read_bytes():
                raise ValueError('New output feed required')
            shutil.copyfile(src/name,feed/name)
        shutil.copytree(src,out)
        return
    def ignore(root,names):
        if Path(root)==rides:return ['Norge','Maps','DRIV-Kongsveien']
        return ['Saved','Logs','Crashes','Backup','__pycache__']
    shutil.copytree(src,out,ignore=ignore)
    (out/RIDE/ROAD).mkdir(parents=True)
    shutil.copyfile(roads/'Oslo.wav',out/RIDE/ROAD/'Oslo.wav')
    (out/'Seed').mkdir()
    (out/'routes.txt').write_text('\\n',encoding='utf-8')
    # These six Windows tracks were originally signed with CRLF. Normalize in
    # memory, so a Linux checkout produces the same downloadable objects.
    windows_tracks = {ROAD + key + '.csv' for key in (*FLANDERS, *CALPE)}
    entries={}; routes=[]
    def asset(rel,source=None):
        if rel not in entries:
            f=source or rides/rel
            data=f.read_bytes()
            if rel in windows_tracks:
                data=data.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
            sha=hashlib.sha256(data).hexdigest()
            dest=feed/sha
            if not dest.exists() or hashlib.sha256(dest.read_bytes()).hexdigest()!=sha:
                dest.write_bytes(data)
            entries[rel]=dict(id=rel.lower().replace('/','.'),version=sha[:16],size=len(data),path=rel,sha256=sha)
        return entries[rel]['id']
    for route,title in TITLES.items():
        files=[]
        def model(*names):
            files.extend(asset(ROAD+n) for n in names)
        def road(*names):
            model(*(n+'.csv' for n in names))
        def atlas(name):
            files.append(asset('Maps/'+name+'.dmap'))
        step=0
        if route=='ghettodromen':
            region='Oslo';atlas('track')
        elif route=='kongsveien':
            region='Oslo';atlas('kong');road('oslo-places')
            for f in sorted((rides/KONG).iterdir()): files.append(asset(KONG+f.name))
        elif 'lysebotn' in route:
            region='Sirdal';atlas('lyse');road('lysebotn')
        elif route in CALPE:
            region='Calpe'; road(route); atlas('calpe')
            model('calpe-relief.bin',route+'.bin',route+'-places.bin',route+'-green.bin')
        elif route in FLANDERS:
            region='Vlaanderen';road(route);model(route+'.be')
            if (rides/'Maps/belgia.dmap').is_file():atlas('belgia')
        elif route=='kopparen':
            region='Fosen';atlas('kopparen');road(route);model('kopparen-land.bin')
        elif route.startswith(('torrox-','hamar-')):
            road(route)
            split(roads/(route+'.bin'),temp)
            if route.startswith('torrox-'):
                region='Torrox';step=2560;atlas(route);atlas('torrox')
                model('torrox-relief.bin',route+'.bin')
            else:
                region='Hamar';step=2048;atlas('gasbu' if route.endswith('gasbu') else 'hamar')
                model('hamar-arena.bin','hamar-flora.bin',*['hamar-extra%d.bin'%i for i in range(6)])
                if route.endswith('gasbu'):model('gasbu-arena.bin')
            for f in sorted(temp.glob(route+'*')):
                files.append(asset(ROAD+f.name,f))
        elif route in ('tryvann','sorkedalen','maridalen','ring3','oslo-3-kings','oslo-spesial','dawn-patrol','enebakk'):
            region='Oslo';atlas('oslo')
            road('oslo-places','tryvann-lots','tryvann-tarn');model('oslo-horizon.bin')
            if route!='tryvann':road(route)
            if route in ('oslo-3-kings','oslo-spesial'):
                road(route+'-retur','sorkedalen','sorkedalen-scene','ring3','ring3-scene','grefsen','grefsen-scene')
                if route=='oslo-spesial':road('ekeberg','ekeberg-scene')
            elif route!='tryvann':
                road(route+'-scene')
                if route=='enebakk':road('enebakk-roadside','enebakk-stops')
        else:raise ValueError('Unknown route '+route)
        if route=='ghettodromen' or route in FLANDERS or route in CALPE:
            for pkg in entries.values():
                if pkg['id'] not in files:continue
                shutil.copyfile(feed/pkg['sha256'],out/'Seed'/pkg['sha256'])
        obj=dict(id=route,title=title,country='Belgia' if route in FLANDERS else 'Spania' if region in ('Torrox','Calpe') else 'Norge',
                 region=region,depends=files,step=step,updated=str(date.today()),**geometry(route,src/'Service'))
        routes.append(obj)
        print(route, obj['km'], obj['ascent'], len(files))
    version='0.5.0.0' if include_network else '0.4.6.1'
    meta=dict(schema=1,platform='windows-x64',version=version,sequence=sequence,minGame=version,maxGame='0.5.99.99' if include_network else '0.4.99.99',
              packages=list(entries.values()),routes=routes)
    if include_network:
        # Ruter/pakk.py invokes this module via runpy outside the launcher folder.
        import runpy
        network=runpy.run_path(str(Path(__file__).resolve().with_name("network49.py")))
        network["extend"](meta,out,feed)
        # These local runtime assets are deliberately absent from the shared data feed.
        for item in meta["packages"]:
            if item["path"].endswith((".bgra",".drv",".pcm",".json")):
                key=item["sha256"]
                shutil.copyfile(feed/key,out/"Seed"/key)
    (out/'catalog.json').write_text(json.dumps(meta,ensure_ascii=False,separators=(',',':')),encoding='utf-8')
    shutil.copyfile(out/'catalog.json',feed/'catalog.json')
    (out/'Versjon.txt').write_text(f'Brostein {version} · Windows x64 · Unreal Engine 5.9\n',encoding='utf-8')

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ['src','out','feed']:ap.add_argument(name,type=Path)
    ap.add_argument('--sequence',type=int,required=True)
    args=ap.parse_args()
    with TemporaryDirectory() as tmp:
        build(args.src.resolve(),args.out.resolve(),args.feed.resolve(),Path(tmp),args.sequence)
