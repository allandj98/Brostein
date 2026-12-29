"""Check the in-game terrain and roof file with the Python standard library."""
from pathlib import Path
import struct
from collections import Counter

data = (Path(__file__).resolve().parents[2] / 'Content/DrivData/oslo-horizon.bin').read_bytes()
magic, nx, ny, buildings = struct.unpack_from('<4sIII', data)
assert (magic, nx, ny) == (b'OSL1', 696, 546)
end = 16 + 2 * nx * ny
assert len(data) == end + 10 * buildings and 13000 <= buildings <= 15800
points = struct.unpack_from(f'<{nx*ny}H', data, 16)
classes = Counter(value >> 13 for value in points)
assert set(classes) == set(range(5)) and classes[0] > 45000 and classes[2] > 38000
assert all(value & 8191 < 8000 for value in points)


def ground(north, east):
    x = round((north + 29400) / 60)
    y = round((east + 14400) / 60)
    assert 0 <= x < nx and 0 <= y < ny
    value = points[nx * y + x]
    return (value & 8191) * .1, value >> 13


assert 515 < ground(4014, -320)[0] < 545  # Tryvann
assert 360 < ground(715, 7268)[0] < 390   # Grefsenkollen
assert ground(-4940, 4400)[0] < 10        # Bjørvika
assert ground(-9850, 1910) == (0, 0)      # Oslofjorden
assert ground(-8860, 2550)[0] > 8         # Island above water
for x, y, base, angle, length, width, height in struct.iter_unpack('<hhhBBBB', data[end:]):
    ground(x, y)
    assert 0 <= base < 8000 and 0 < height <= 140
    assert min(length, width) >= 5 and max(length, width) <= 190
    assert not (-5260 < x < -4780 and 4070 < y < 4930), 'Overlaps the waterfront models'
print(f'Oslo panorama OK | {nx*ny} terrain points | {buildings} buildings')
