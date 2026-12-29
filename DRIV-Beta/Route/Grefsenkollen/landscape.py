"""Generate scenery for the reusable Tåsen to Grefsenkollen link.

Run python landscape.py SOURCE after grefsen.py. SOURCE is the same directory
as used by Maridalen, with osm.json and dtm.tiff. If supplied, signs.csv is
the NVDB sign inventory. Only mapped OSM limits and crossings are required.

Map data © OpenStreetMap contributors via BBBike (ODbL 1.0).
Heights © Kartverket, DTM (CC BY 4.0). The ski lodge and pitch locations
are surveyed footprints. Their facades, lighting and furniture are art.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys

import cv2
import numpy as np

HERE = Path(__file__).resolve().parent
DATA = HERE.parents[1] / 'Content' / 'DrivData'
sys.path.insert(0, str(HERE.parent / 'Maridalen'))
import scene

PITCHES = {'Muselunden kunstgressbane', 'Muselunden minibane', 'Skeidbanen',
           'Nordre Åsen kunstgressbane 1', 'Nordre Åsen kunstgressbane 2'}


def landmarks(source):
    ways, nodes = scene.read_osm(source)
    sites = []
    keep = []
    for tags, points in ways:
        name = tags.get('name')
        if name == 'Grefsenkollen' and tags.get('building'):
            label = 'SPORTSSTUE'
        elif name in PITCHES and tags.get('sport') == 'soccer':
            label = 'PITCH'
        elif tags.get('location') == 'underground' or tags.get('building') == 'bunker':
            continue
        else:
            keep.append((tags, points))
            continue
        # A and B are actual map dimensions in the common Gressbanen frame.
        sites.append((label, *scene.rectangle([scene.loc(p) for p in points])))
    assert len(sites) == 1 + len(PITCHES), 'Check map names against the OSM source'
    features, houses, roads, points, _, farms = scene.prepare(keep, nodes)
    # Keep the last bus stop plate clear of the finish gate and turn apron.
    points = [(tag, p) for tag, p in points
              if np.linalg.norm(np.subtract(p, [696.4, 7294.0])) > 27.]
    return features, houses, roads, points, sites, farms


def generate(source, output):
    cv2.setNumThreads(2)
    path = np.loadtxt(DATA / 'grefsen.csv', delimiter=',')
    assert len(path) == 3950
    # Sit signs back from the turns. On the return, the same landmarks face
    # the rider on the other verge. Stations are metres from the tunnel seam.
    signs = [(1114, 'STORO', False), (2524, 'SINSEN', False),
             (3302, 'MUSELUNDEN', False), (3792, 'NORDRE ÅSEN', False),
             (4922, 'GREFSENKOLLEN', False), (7646, 'SPORTSSTUA', False),
             (5148, 'KJELSÅSVEIEN', True), (3522, 'SINSEN', True)]
    # Keep near-side trees out of the view of the artificial turf and the
    # timber lodge. Open two sight lines southwest over the city on descent.
    openings = [(-1554, 6139, -1471, 6187, 48), (-1474, 6095, -1471, 6187, 42),
                (-1118, 6154, -1103, 6278, 46), (-1028, 6227, -1103, 6278, 36),
                (640, 7257, 715, 7268, 43), (690, 7292, 715, 7268, 38),
                (653, 7250, 401, 7117, 53), (555, 7203, 277, 6896, 58)]
    with TemporaryDirectory() as tmp:
        work = Path(tmp)
        shutil.copyfile(HERE / 'grefsen.json', work / 'grefsen.json')
        shutil.copyfile(DATA / 'grefsen.csv', work / 'grefsen.csv')
        if (source / 'signs.csv').is_file():
            shutil.copyfile(source / 'signs.csv', work / 'signs.csv')
        platforms = {'SPORTSSTUE': [(-24., 0., 16., 41., -2.98),
                                    (-11.6, 22., 11., 5., -3.1)]}
        scene.generate(work, work, 'grefsen', scene.terrain_sampler(source),
                       landmarks(source), signs, openings, platforms)
        target = work / 'grefsen-scene.csv'
        rows = target.read_text('utf8').splitlines()
        assert sum(r.startswith('0,') for r in rows) == len(path)
        assert sum(r.endswith(',PITCH') for r in rows) == len(PITCHES)
        assert sum(r.endswith(',SPORTSSTUE') for r in rows) == 1
        assert sum(r.startswith('24,') for r in rows) == len(signs)
        output.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(target, output / target.name)


if __name__ == '__main__':
    generate(Path(sys.argv[1]), Path(sys.argv[2]) if len(sys.argv) > 2 else DATA)
