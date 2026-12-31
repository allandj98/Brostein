"""Compile the files exported through the editor's handlers in isolation."""
from pathlib import Path
from tempfile import TemporaryDirectory
import os, json, sys, argparse, hashlib
from compile import ROOT, HERE, prepare
from build import FR, load

def verify(partial):
    qa=ROOT/'qa48'
    sys.path.insert(0,str(HERE))
    graphs=['oslo','west']+[a for a in FR if not partial or (ROOT/a/'network.json').is_file()]
    files=[qa/f'ui-proof-{i}.json' for i in range(4)]
    files+=[qa/f'drawn-{area}.json' for area in graphs[2:]]
    files.extend([qa/'last-sprint.json',qa/'drawn-madeleine.json',HERE/'custom-fr-test.json'])
    def digest(f):return hashlib.sha256(f.read_bytes()).hexdigest()
    html=ROOT/'Brostein-Ruteverksted.html'
    script=html.read_text('utf8')
    layers=json.JSONDecoder().raw_decode(script.split('const Background=',1)[1])[0]
    assert layers==load('layers')
    embedded=json.JSONDecoder().raw_decode(script.split('const Atlas=',1)[1])[0]
    assert sorted(embedded)==sorted(graphs)
    for area in graphs:
        assert embedded[area]==json.loads((ROOT/area/'network.json').read_bytes()),'Graf oppdatert, bygg HTML på nytt for '+area
    report=dict(html=digest(html),graphs={area:digest(ROOT/area/'network.json') for area in graphs},exports={})
    with TemporaryDirectory(dir=HERE) as tmp:
        try:
            os.chdir(tmp)
            import roads47 as engine
            for f in files:
                graph,route,area=prepare(f,engine)
                engine.book(graph,route,area)
                stem=engine.out/route['id']
                meta=engine.load(stem.with_suffix('.meta'))
                assert meta['seconds220']>=meta['seconds280']>=meta['seconds300']>0
                lines=stem.with_suffix('.bin').read_text('utf8').splitlines()
                entries=[row.split('\t')for row in lines if row.startswith('G\t')]
                assert len(entries)==len(route['segments'])
                assert all(0<=float(start)<float(end)<=round(meta['km']*1000) for _,start,end,key,label in entries)
                if f.name=='last-sprint.json':
                    sprints=[r for r in entries if r[3].startswith('sprint-')]
                    assert len(sprints)==1 and float(sprints[0][1])>meta['km']*500
                entry=dict(graph=area,route=route['id'],km=meta['km'],ascent=meta['ascent'],
                           seconds220=meta['seconds220'],csv=digest(stem.with_suffix('.csv')),
                           bin=digest(stem.with_suffix('.bin')),segments=entries)
                report['exports'][f.name]=entry
                if f.name=='custom-fr-test.json':
                    from_map=report['exports']['drawn-madeleine.json']
                    assert entry['csv']==from_map['csv']
                    assert [(r[1],r[2],r[4]) for r in entries]==[(r[1],r[2],r[4])for r in from_map['segments']]
                    for ext in ('csv','bin'):
                        target=ROOT/'data'/('custom-fr-test.'+ext)
                        if target.exists():
                            assert entry[ext]==digest(target),'Testpakken har eldre geometri eller spurt'
            print('Kontrollert',len(files),'rutefiler og',len(graphs),'delnett. Prøveruten fra kartet ga samme kjørelinje og spurt som custom-fr-test.')
        finally:
            os.chdir(HERE)
    name='verified-partial.json' if partial else 'verified.json'
    (qa/name).write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--partial',action='store_true',help='Bare delnett som finnes. For utvikling mens kartene opprettes.')
    verify(parser.parse_args().partial)
