"""Check all split geometry against the original exporter, independently of Unreal."""
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import unittest

from split_hamar import COURSES, ROAD, read, split

ARCHIVES = Path(__file__).resolve().parents[2] / 'DRIV-Beta/Route/HamarSpania'


def records(data, step):
    if len(data) % step:
        raise ValueError('Incomplete row')
    return Counter(data[i:i + step] for i in range(0, len(data), step))


def road_rows(data):
    tag, count = struct.unpack_from('<4sI', data)
    assert tag == b'HAM2'
    p = 8
    for _ in range(count):
        faces, plants = struct.unpack_from('<II', data, p)
        p += 8
        end = p + 40 * faces
        p2 = end + 24 * plants
        yield data[p:end], data[end:p2]
        p = p2
    assert p == len(data)


class StreamGeometry(unittest.TestCase):
    def decode(self, out, route):
        kind = 1 if route.startswith('hamar-') else 2
        total = COURSES[route]
        cells = []
        for i, file in enumerate(sorted(out.glob(route + '.*.dhd'))):
            data = file.read_bytes()
            self.assertEqual(file.name, f'{route}.{i:03d}.dhd')
            self.assertLess(len(data), 16000000)
            tag, start, count, schema = struct.unpack_from('<4sIII', data)
            self.assertEqual((tag, start, count, schema),
                             (b'DHD1', i*16, min(16, total - i*16), kind))
            p = 16
            for _ in range(count):
                n, m = struct.unpack_from('<II', data, p)
                p += 8
                cells.append((data[p:p+n], data[p+n:p+n+m]))
                p += n + m
            self.assertEqual(p, len(data))
        self.assertEqual(len(cells), total)
        self.assertEqual(cells[-2:], [(b'', b'')] * 2)
        return cells

    def test_hamar_without_network_and_with_all_details(self):
        with TemporaryDirectory() as folder:
            for name in ('hamar-gasbu', 'hamar-tangen'):
                with self.subTest(route=name):
                    path = ARCHIVES / (name + '.bin.gz')
                    out = Path(folder)
                    split(path, out)
                    details = self.decode(out, name)
                    base = (out / (name + '.base')).read_bytes()
                    self.assertFalse((out / (name + '.bin')).exists())
                    self.assertLess(len(base), .8 * len(read(path)))
                    for original, local, optional in zip(road_rows(read(path)), road_rows(base),
                                                          details, strict=True):
                        self.assertEqual(records(original[0], 40), records(local[0] + optional[0], 40))
                        self.assertEqual(original[1], local[1] + optional[1])
                        self.assertFalse(any((t & 0xffffff) in ROAD for t, in
                                             struct.iter_unpack('<I36x', optional[0])))

    def test_coast_permanent_layer_and_exact_detail_offsets(self):
        with TemporaryDirectory() as folder:
            for name in (route for route in COURSES if route.startswith('torrox-')):
                with self.subTest(route=name):
                    path = ARCHIVES / (name + '.bin.gz')
                    out = Path(folder)
                    split(path, out)
                    details = self.decode(out, name)
                    count = COURSES[name]
                    for idx, layer in enumerate(('-places', '-green')):
                        start = 16 + idx*4
                        original = read(ARCHIVES / (name + layer + '.bin.gz'))
                        base = (out / (name + layer + '.base')).read_bytes()
                        orig_index = struct.unpack_from(f'<{count+1}I', original, start)
                        low_index = struct.unpack_from(f'<{count+1}I', base, start)
                        self.assertEqual(orig_index[0], low_index[0])
                        self.assertEqual(len(base), low_index[-1])
                        header = start + 4*(count+1)
                        self.assertEqual(original[header:orig_index[0]], base[header:low_index[0]])
                        for j in range(count):
                            local = base[low_index[j]:low_index[j+1]]
                            data = original[orig_index[j]:orig_index[j+1]]
                            if j < count-2:
                                self.assertEqual(local, bytes(12) if idx == 0 else b'')
                                self.assertEqual(details[j][idx], data)
                            else:
                                self.assertEqual(local, data)

    def test_reject_truncated_source(self):
        with TemporaryDirectory() as folder:
            path = Path(folder, 'hamar-gasbu.bin')
            path.write_bytes(struct.pack('<4sIII', b'HAM2', 253, 61000, 100))
            with self.assertRaises(ValueError):
                split(path, Path(folder))
            self.assertFalse(list(Path(folder).glob('*.dhd')))


if __name__ == '__main__':
    unittest.main()
