"""Independent binary reader for the synthetic Swift integration test."""
from pathlib import Path
import struct
import base64
import gzip
import hashlib
import json
import re
import sys


def crc(data):
    table = [0, 0xCC01, 0xD801, 0x1400, 0xF001, 0x3C00, 0x2800, 0xE401,
             0xA001, 0x6C00, 0x7800, 0xB401, 0x5000, 0x9C01, 0x8801, 0x4400]
    result = 0
    for b in data:
        for n in (b, b >> 4):
            result = (result >> 4) ^ table[result & 15] ^ table[n & 15]
    return result


def records(path):
    raw = path.read_bytes()
    assert raw[:2] == bytes([14, 32]) and raw[8:12] == b".FIT" and len(raw) == 16 + struct.unpack_from("<I", raw, 4)[0]
    assert crc(raw[:14]) == 0 and crc(raw) == 0
    definitions, result = {}, {}
    pos = 14
    while pos < len(raw)-2:
        header = raw[pos]
        pos += 1
        local = header & 15
        if header & 64:
            reserved, endian, number, count = struct.unpack_from("<BBHB", raw, pos)
            assert not reserved and not endian
            pos += 5
            definitions[local] = number, [struct.unpack_from("BBB", raw, pos+3*i) for i in range(count)]
            pos += count*3
        else:
            number, fields = definitions[local]
            values = {}
            for key, size, kind in fields:
                buffer = raw[pos:pos+size]
                assert len(buffer) == size
                values[key] = buffer.rstrip(b"\0").decode() if kind == 7 else int.from_bytes(buffer, "little")
                pos += size
            result.setdefault(number, []).append(values)
    assert pos == len(raw)-2
    return result


def backup(folder):
    packets = json.loads((folder / "requests.json").read_bytes())
    assert len(packets) == 2
    data = []
    for item in packets:
        assert set(item) == {"p_key", "p_data", "p_digest", "p_before"} and item["p_before"] is None
        raw = gzip.decompress(base64.b64decode(item["p_data"], validate=True))
        assert item["p_digest"] == hashlib.sha256(raw).hexdigest()
        data.append(raw.decode())
    key = packets[0]["p_key"]
    assert re.fullmatch(r"Treningsdagbok/tryvann_[a-f0-9]{32}\.stream", key)
    assert packets[1]["p_key"] == key.removesuffix("stream") + "tour"
    assert len(data[0].splitlines()) == 4 and data[0].splitlines()[-1].startswith("4|20|")
    metadata = data[1].split("|")
    assert len(metadata) == 11 and metadata[0] == "DRIV1" and metadata[5] == "0"
    assert metadata[7] == "1" and int(metadata[8]) > 621355968000000000
    assert float(metadata[9]) == 85 and metadata[10].endswith(" · Assistert distanse")
    assert gzip.decompress((folder / "blocks.gz").read_bytes()) == b"3" * 140000
    print("PASS independent Windows-format backup read, insert only, assistance, multi-block gzip and SHA256")


def check(folder):
    backup(folder)
    files = list((folder / "Diary").glob("*/*.fit"))
    assert len(files) == 2 and files[0].parent != files[1].parent and files[0].stem != files[1].stem
    seen = set()
    for file in files:
        fit = records(file)
        assert 1 == len(fit[0]) == len(fit[18]) == len(fit[19]) == len(fit[34])
        assert fit[18][0][8] == 4000 and fit[18][0][9] == 2000 and fit[18][0][6] == 58
        points = fit[20]
        assert [p[253] for p in points] == [1800000000 - 631065600 + t for t in [1, 2, 4]]
        assert [p[5] for p in points] == [500, 1000, 2000]
        assert [p[4] for p in points] == [89, 255, 89] and [p[3] for p in points] == [150, 255, 150]
        assert all(p[2] / 5 - 500 == 108 and p[6] == 5000 and p[7] == points[0][7] for p in points)
        watts = points[0][7]
        assert ("Assistert" in fit[0][0][8]) == (watts == 180)
        seen.add(watts)
    assert seen == {180, 300}
    print("PASS independent FIT read, header and file CRC, time, missing values, distance, speed, altitude, cadence, HR, watts")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
