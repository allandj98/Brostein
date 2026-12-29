"""Offline check of the catalogue, plot dimensions and road clearance."""
import csv
import math
from collections import Counter, defaultdict
from pathlib import Path
import numpy as np

DATA = Path(__file__).resolve().parents[2] / 'Content' / 'DrivData'
ROUTES = ('enebakk', 'dawn-patrol', 'maridalen', 'sorkedalen', 'ring3',
          'grefsen', 'ekeberg', 'tryvann', 'kongsveien', 'oslo-3-kings', 'oslo-spesial')


def frame(route):
    if route == 'kongsveien':
        p = DATA.parents[2] / 'DRIV-Kongsveien/Content/DrivData/kongsveien.csv'
        return np.loadtxt(p, delimiter=',', usecols=(0, 1)) + [-4971.665, 4259.7872]
    return np.loadtxt(DATA / (route + '.csv'), delimiter=',', usecols=(0, 1))


def check():
    cells = defaultdict(list)
    for route in ROUTES:
        for x, y in frame(route):
            cells[int(x//100), int(y//100)].append((x, y))
    cells = {k: np.array(v) for k, v in cells.items()}
    labels = Counter()
    seen = set()
    gap = math.inf
    with (DATA / 'oslo-places.csv').open(encoding='utf8') as f:
        for row in csv.reader(f):
            assert len(row) == 9 and row[0] == '31', row
            label = row[8]
            assert 0 < len(label) <= 48 and label == label.strip()
            labels[label] += 1
            x, y, z, angle, front, depth, height = map(float, row[1:8])
            assert np.isfinite([x, y, z, angle, front, depth, height]).all()
            assert (x, y) not in seen and 8 <= front < 55 and 7 <= depth < 45 and 3 < height < 30
            seen.add((x, y))
            i, j = int(x//100), int(y//100)
            far = y > 19000 and label.startswith(('SK:', 'SV:'))
            radius = 3 if far else 1
            nearby = np.concatenate([cells[u, v] for u in range(i-radius, i+radius+1)
                                     for v in range(j-radius, j+radius+1) if (u, v) in cells]) - [x, y]
            assert np.linalg.norm(nearby, axis=1).min() <= (260 if far else 100)
            c, s = math.cos(angle), math.sin(angle)
            local = nearby @ [[c, -s], [s, c]]
            margin = np.linalg.norm(np.maximum(np.abs(local)-[depth/2, front/2], 0), axis=1).min()
            gap = min(gap, margin)
            assert margin > 4.0, (row, margin)
    assert 300 <= len(seen) <= 4000
    for label in ('KIWI', 'REMA 1000', 'Circle K', 'SK:Skullerud skole', 'SK:Maridalen skole',
                  'SK:Ulsrud videregående skole', 'ST:Coop Prix Besserud', 'ST:SPAR Flateby',
                  'SK:Ytre Enebakk skole', 'SV:Enebakk rådhus', 'SK:Mjær ungdomsskole'):
        assert labels[label], label
    lots = np.loadtxt(DATA / 'tryvann-lots.csv', delimiter=',')
    assert lots.shape[1] == 4 and len(lots) > 100 and np.isfinite(lots).all()
    assert np.all(np.diff(lots[:, 0]) >= 0) and np.all((0 <= lots[:, 0]) & (lots[:, 0] < 1990))
    assert np.all((11.49 <= abs(lots[:, 1])) & (abs(lots[:, 1]) <= 64))
    print(len(seen), 'sites,', len(lots), 'residential lots, road clearance', round(gap, 2), 'm')


if __name__ == '__main__':
    check()
