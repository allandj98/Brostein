"""Bake Ekeberg from the Oslo road and terrain modules, with no live map requests."""
from pathlib import Path
import sys, shutil
import numpy as np
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent/'Maridalen'))


def clear_sites(out):
    """Reserve the three surveyed pitches, opera quay and the two tram alignments.
    Keep all road rows, terrain tiles, mapped houses and traffic signs intact.
    """
    xy = np.loadtxt(out/'ekeberg.csv', delimiter=',')[:1761,:2]
    stage = xy[0] + np.array([-182.8106,158.2612])
    def reserved(x,y):
        if -5200 < x < -4850 and 4150 < y < 4630:
            dx, dy = x-stage[0], y-stage[1]
            u = 127.3-.43051*dx+.902586*dy
            v = -48.95-.902586*dx-.43051*dy
            if -12 < u < 234 and -123 < v < 2:
                return True
        if -7150 < x < -6500 and 5700 < y < 6300:
            for cx,cy in [(-6656.1,5849.7),(-6954.2,5971.4),(-7021.8,6117.7)]:
                dx,dy = x-cx,y-cy
                if abs(-.931*dx+.365*dy)<56 and abs(.365*dx+.931*dy)<37:
                    return True
        if -7100 < x < -5500 and 4500 < y < 5600:
            v = xy - [x,y]
            dist2 = np.einsum('ij,ij->i',v,v)
            i = int(np.argmin(dist2))
            if dist2[i] < 19**2 and (1596 <= i*2 <= 2164 or 2492 <= i*2 <= 3368):
                dx,dy = xy[i+1]-xy[i-1]
                side = (v[i,0]*dy-v[i,1]*dx)/np.hypot(dx,dy)
                return (-15.5 < side < -5.4) if i*2 <= 2164 else (-18.5 < side < -7.)
        return False

    source = out/'ekeberg-scene.csv'
    rows = source.read_text(encoding='utf8').splitlines()
    result = [rows[0]]
    for row in rows[1:]:
        kind,x,y,_ = row.split(',',3)
        if kind in ('1','2','3','9') and reserved(float(x),float(y)):
            continue
        result.append(row)
    if len(result) != len(rows):
        source.write_text('\n'.join(result)+'\n', encoding='utf8')
    print('Ekeberg landmark clearance', len(rows)-len(result), 'props removed')


def generate(directory):
    import cv2
    import scene
    out = here.parents[1]/'Content'/'DrivData'
    shutil.copyfile(out/'ekeberg.csv', directory/'ekeberg.csv')
    shutil.copyfile(here/'ekeberg.json', directory/'ekeberg.json')
    cv2.setNumThreads(2)
    features=scene.prepare(*scene.read_osm(directory, bounds=(10.705,59.865,10.849,59.957)))
    features[1][:] = [pair for pair in features[1] if pair[0].get("name") != "Operahuset i Oslo"]
    terrain=scene.terrain_sampler(directory,west=260000,north=6655000)
    plates=[(1390,'KONGSVEIEN',False),(3410,'SPORTSPLASSEN',False),
            (5512,'EKEBERGVEIEN',False),(6420,'EKEBERG',False),(7190,'EKEBERGSLETTA',False),
            (8170,'RYEN',False),(10450,'ENEBAKKVEIEN',False),(12720,'GALGEBERG',False),
            (14780,'CARL BERNERS PLASS',False),(16250,'SINSEN',False),(16630,'GREFSENKOLLEN',False)]
    scene.generate(directory,out,'ekeberg',terrain,features,waymarks=plates)
    clear_sites(out)

if __name__=='__main__':
    generate(Path(sys.argv[1]))
