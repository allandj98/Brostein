"""Validate an export before building local test data, without editing the installed game."""
import os, sys, math, re, json, argparse
from pathlib import Path
from tempfile import TemporaryDirectory
from collections import Counter
HERE=Path(__file__).resolve().parent
ROOT=HERE/'build'

def valid(cond,what):
    if not cond:raise ValueError(what)

def label(x,limit):
    valid(isinstance(x,str) and x.strip() and len(x)<=limit
          and all(c.isprintable()for c in x),'Manglende eller ugyldig navn.')
    return x.strip()

def number(x):
    valid(type(x) in (int,float) and math.isfinite(x),'Ugyldig måltall.')
    return x

def prepare(f,engine):
    valid(f.stat().st_size<2_000_000,'Rutefilen er for stor.')
    o=json.loads(f.read_bytes())
    valid(isinstance(o,dict),'Velg én rute.')
    area=o.get('area')
    valid(area in ('oslo','west') or area in engine.FR,'Ukjent område.')
    graph=engine.load(ROOT/area/'network.json')
    key=o.get('id')
    valid(key!='custom-eidsdal','Denne ID-en er reservert for fergeforbindelsen.')
    valid(isinstance(key,str) and re.fullmatch(r'custom-[a-z0-9-]{1,57}',key),'Kun egne ruter kan kompileres her.')
    name=label(o.get('name'),74)
    path=o.get('path')
    valid(isinstance(path,list) and 0<len(path)<=8000,'Manglende eller for lang veiliste.')
    proto={'id':key,'name':name,'path':path,'area':area,'aliases':'','segments':[],
           'description':label(o.get('description','Egen rute'),180)}
    dist,prev,cache=0.,None,{}
    for n,k in enumerate(path):
        valid(isinstance(k,str),'Ugyldig veireferanse.')
        e=graph['edges'].get(k.removeprefix('-'))
        valid(e and not e.get('missing'),'Veien '+k+' er ikke bygget.')
        valid(e.get('surface')!='ferry','Eksporter sykkeletappene på hver side av fergen separat.')
        rev=k.startswith('-')
        valid(not (rev and e.get('direction')=='forward'),'Ugyldig retning.')
        a,b=(e['b'],e['a'])if rev else (e['a'],e['b'])
        valid(prev is None or a==prev,'Mangler forbindelse ved '+k+'.')
        prev=b
        if k not in cache:
            cache[k]=float(engine.length(engine.project(e['points'],area))[-1])
        lo,hi=0.,cache[k]
        if not n and 'from_m'in o:lo=proto['from_m']=number(o['from_m'])
        if n==len(path)-1 and 'to_m'in o:hi=proto['to_m']=number(o['to_m'])
        valid(0<=lo<hi<=cache[k]+.00001,'Ugyldig delstrekning.')
        dist+=hi-lo
    valid(70<=dist<250000,'Ruten må være minst 70 m og under 250 km.')
    segments=o.get('segments',[])
    valid(isinstance(segments,list)and len(segments)<=4096,'Ugyldig segmentliste.')
    for s in segments:
        valid(isinstance(s,dict),'Ugyldig segment.')
        segment=label(s.get('id'),64)
        valid(re.fullmatch(r'(?:sprint|lap)-[a-z0-9-]+',segment),'Ugyldig segment-ID.')
        start,end=number(s.get('start')),number(s.get('end'))
        valid(0<=start<end<=dist+.06,'Segmentet ligger utenfor ruten.')
        proto['segments'].append({'id':segment,'name':label(s.get('name'),74),'start':start,'end':end})
    return graph,proto,area

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('file',type=Path)
    parser.add_argument('--check',action='store_true',help='Kompiler i en midlertidig mappe og kontroller resultatet.')
    args=parser.parse_args()
    chosen=args.file.resolve(strict=True)
    sys.path.insert(0,str(HERE))
    with TemporaryDirectory(dir=HERE)as sandbox:
        os.chdir(sandbox if args.check else ROOT)
        try:
            import roads47 as engine
            graph,route,area=prepare(chosen,engine)
            engine.book(graph,route,area)
            name=route['id']
            paths=[engine.out/(name+'.'+k)for k in ('meta','bin','csv')]
            for p in paths:valid(p.stat().st_size>0,'Tom fil.')
            meta=engine.load(paths[0])
            valid(meta['seconds220']>=meta['seconds280']>=meta['seconds300']>0,'Ugyldig prognose.')
            print(f"{meta['name']}  {meta['km']:.3f} km  {meta['ascent']} hm  {meta['seconds220']} s ved 220 W")
            if args.check:print('Kontroll bestått. Ingen installasjonsfiler endret.')
            else:print('Bygget i',engine.out.resolve())
        finally:os.chdir(HERE)
if __name__=='__main__':
    try:main()
    except (KeyError,ValueError,OSError,AssertionError,TypeError)as err:
        sys.exit(f"Kunne ikke bygge ruten. {err}")
