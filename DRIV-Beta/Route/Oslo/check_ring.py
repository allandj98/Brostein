"""Offline Ring 3 lane and articulated trailer checks, in metres."""
from check import read


def unit(v):
    return v / abs(v)


def trailer_distance(local):
    # Rectangle enclosing the trailer, measured from the fifth wheel.
    return abs(complex(max(0., -11.1 - local.real, local.real - 1.5),
                       max(0., abs(local.imag) - 1.27)))


def check():
    # Complex X + iY coordinates let us rotate into each vehicle's frame.
    # Positive Y is the right side of an eastbound travel direction.
    road = [complex(x, y) for x, y, _ in read("ring3")[:5500] + read("grefsen")]
    right = [0j] + [1j * unit(b - a) for a, b in zip(road, road[2:])] + [0j]
    median = [p - n * 5.24 for p, n in zip(road, right)]
    stations = range(5140, 13751, 2)
    for direction, bore, lane, routes in (
        (1, 0., -1.95, [("oslo-3-kings", 17168)]),
        (-1, -10.27, -8.32, [("oslo-3-kings-retur", 18906), ("oslo-spesial", 40232)]),
    ):
        cars = [p + n * lane for p, n in zip(road, right)]
        for name, origin in routes:
            line = read(name)
            # Sample the actual baked cycling line at the same road stations.
            rider = {s // 2: complex(*line[(origin + direction * s) // 2][:2])
                     for s in range(5120, 13771, 2)}
            bike_gap, rail_gap = float("inf"), float("inf")
            for s in stations:
                i = s // 2
                across = (rider[i] - road[i]) / right[i]
                assert abs(across - (bore + direction * 2.80)) < .002, (name, s, across)
                d = direction
                axis = unit(cars[i+d] - cars[i-d])
                advance = (rider[i+d] - rider[i]) / axis
                assert 1.5 < advance.real < 2.5, (name, s, advance)
                # In travel order the divider, overtaking truck and cyclist
                # must be separated, with clearance inside either tunnel.
                assert ((cars[i] - median[i]) / axis).imag > 1.4 + .4, (name, s)
                assert ((rider[i] - cars[i]) / axis).imag > 1.4 + .5 + 1.5, (name, s)
                assert abs(across.real - bore) + .5 < 4.4, (name, s)
                # Mirror RingTraffic.inl. The bogie follows the lane 10.1 m
                # behind the cab. Check the entire trailer on curved sections.
                pin = cars[i] - 1.58 * axis
                bogie = .95 * cars[i-5*d] + .05 * cars[i-6*d]
                trailer = unit(pin - bogie)
                for j in range(i-9, i+10):
                    bike_gap = min(bike_gap, trailer_distance((rider[j] - pin) / trailer) - .5)
                    rail_gap = min(rail_gap, trailer_distance((median[j] - pin) / trailer) - .4)
                assert bike_gap > 1.5 and rail_gap > .5, (name, s, bike_gap, rail_gap)
            print(f"PASS {name}, {len(stations)} stations, trailer clearances "
                  f"{bike_gap:.2f} m to rider, {rail_gap:.2f} m to median")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run python check_ring.py without -O")
    check()
