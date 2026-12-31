"""Build one self-contained HTML route editor from the checked-in Brostein data."""
import argparse
import base64
import gzip
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
WORK = HERE/'build'
FR = ('paris','roubaix','azur','ventoux','oisans','galibier')
AREAS = ('oslo','west',*FR)


def load(name):
    with gzip.open(HERE/(name+'.json.gz'), 'rt', encoding='utf-8') as f:
        return json.load(f)


def compact(data):
    return json.dumps(data, ensure_ascii=False, separators=(',',':'), allow_nan=False).replace('<','\\u003c')


def build(local=None):
    graphs = load('graphs')
    background = load('layers')
    if set(graphs) != set(AREAS) or set(background) != set(AREAS):
        raise ValueError('Expected eight map areas')
    WORK.mkdir(exist_ok=True)
    for area in AREAS:
        graph = graphs[area]
        if local and (local/area/'network.json').is_file():
            graph = graphs[area] = json.loads((local/area/'network.json').read_bytes())
        if not graph['edges'] or any(e[k] not in graph['nodes'] for e in graph['edges'].values() for k in ('a','b')):
            raise ValueError('Invalid edge in '+area)
        folder = WORK/area
        folder.mkdir(exist_ok=True)
        (folder/'network.json').write_bytes(compact(graph).encode())
        print(area, len(graph['edges']), 'connections')
    def text(file):
        return (HERE/file).read_text(encoding='utf-8-sig')
    template = text('template.html')
    image = HERE.parents[3]/'DRIV-UE-Kilde/Brand/tempo.png'
    logo = base64.b64encode(image.read_bytes()).decode('ascii')
    for tag, value in [('LOGO',logo),('CORE',text('core.js')),('PLAN',text('plan.js')),
                       ('APP',text('app.js')),('ATLAS',compact(graphs)),('BACKGROUND',compact(background))]:
        token = '/*__'+tag+'__*/'
        if template.count(token) != 1:
            raise ValueError('Missing or duplicate template marker: '+tag)
        template = template.replace(token,value)
    if template.count('</script>') != 1:
        raise ValueError('Check editor scripts')
    out = WORK/'Brostein-Ruteverksted.html'
    out.write_bytes(template.encode())
    print(out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--local', type=Path, help='Override selected graphs via a folder containing <area>/network.json')
    build(parser.parse_args().local)
