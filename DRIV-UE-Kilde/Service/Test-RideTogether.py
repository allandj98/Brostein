"""Independent FIT comparison and isolated IPC regressions for Ride Together.

Requires Python 3 + fitdecode. Pass --mock <QA/Service/Mock.exe> --work <scratch>
or --evidence <RideA> <RideB> --watts 300 180 --seconds 3600. Evidence mode
reads only explicitly marked QA folders, never an installed rider's profile.
"""
import argparse
import math
import runpy
import uuid
import xml.etree.ElementTree as ET
from collections import defaultdict
from pathlib import Path


source = Path(__file__).resolve().parent
verify_fit = runpy.run_path(str(source / "Test-Diary.py"))["verify_fit"]
helpers = runpy.run_path(str(source / "Test-Recovery.py"))
Mock, write = helpers["Mock"], helpers["write"]


def check_stream(base, watts=None, minimum=0, assisted=True, manual=True):
    """Check every sample against FIT at the format's one-second resolution."""
    receipt = base.with_suffix(".tour").read_text(encoding="utf-8-sig").strip().split("|")
    assert receipt[0] == "DRIV1" and receipt[7] == str(int(not manual))
    if assisted:
        assert float(receipt[1]) == float(receipt[5]) == 0
        assert receipt[10].endswith(" · Assistert distanse") or base.with_suffix(".together").exists()
    total = float(receipt[6])
    meters = float(receipt[2])
    assert total >= minimum and meters > 0, (total, minimum, meters)
    rows = verify_fit(base.with_suffix(".fit"))
    session, = rows["session"]
    if assisted:
        assert "Assisted" in session["sport_profile_name"] or "Hold sammen" in session["sport_profile_name"]
    assert abs(session["total_timer_time"] - total) <= .00051
    assert abs(session["total_distance"] - meters) <= .00501
    assert abs(session["total_ascent"] - float(receipt[3])) <= .501
    records = {int((r["timestamp"] - session["start_time"]).total_seconds()): r for r in rows["record"]}
    assert records[0]["distance"] == 0
    assert all(records[0][key] is None for key in ("power", "heart_rate", "cadence"))
    groups = defaultdict(list)
    last_s = last_m = last_pause = 0
    n = 0
    for line in base.with_suffix(".stream").read_text(encoding="utf-8-sig").splitlines():
        f = [float(x) for x in line.split("|")]
        s, m, pause = f[0], f[1], f[14]
        assert 0 < s - last_s and 0 <= m - last_m <= 35 * (s - last_s) + .005
        assert pause >= last_pause
        if watts is not None:
            assert abs(f[4] - watts) <= .01, (s, f[4], watts)
        groups[math.ceil(s + pause)].append((min(1, s - last_s), f))
        last_s, last_m, last_pause = s, m, pause
        n += 1
    assert abs(last_s - total) < .00001 and abs(last_m - meters) < .001
    assert abs(session["total_elapsed_time"] - (total + last_pause)) <= .00101
    assert set(records) == {0, *groups}
    for stamp, inputs in groups.items():
        r = records[stamp]
        end = inputs[-1][1]
        assert abs(r["distance"] - end[1]) <= .00501, (stamp, r["distance"], end[1])
        assert abs(r["altitude"] - end[8]) <= .10001, (stamp, r["altitude"], end[8])
        for key, index in (("power", 4), ("cadence", 5), ("heart_rate", 6)):
            valid = [(dt, f[index]) for dt, f in inputs if f[index] >= (1 if key == "heart_rate" else 0)]
            if not valid:
                assert r[key] is None, (stamp, key, r[key])
                continue
            expected = sum(dt * value for dt, value in valid) / sum(dt for dt, _ in valid)
            assert r[key] is not None and abs(r[key] - expected) <= .50001, (stamp, key, r[key], expected)
    print(f"PASS FIT CRC, {n} source samples, {len(records)} records, {total:.3f} s active, "
          f"{last_pause:.3f} s paused, {meters:.2f} m, {session['avg_power']} W")
    return rows


def evidence(path, watts, seconds, assisted):
    root = Path(path).resolve()
    assert (root / "qa.local").is_file() and (root / "keep-evidence.qa").is_file()
    directory = root / "StandaloneQA" / "Evidence"
    assert directory.resolve().is_relative_to(root)
    fit, = directory.glob("*.fit")
    assert fit.stem.startswith("tryvann_") and uuid.UUID(fit.stem[8:]).int
    assert list(directory.glob("*.tour")) == [fit.with_suffix(".tour")]
    assert list(directory.glob("*.stream")) == [fit.with_suffix(".stream")]
    check_stream(fit, watts, seconds, assisted=assisted)
    return fit.stem


def exercise(mock):
    (mock.ipc / "keep-evidence.qa").touch()
    assert not mock.start()["login"]
    user = mock.call("login", "A" * 16 + "|1")
    assert not user["guest"] and not user["diary"]
    assert {r["route"] for r in user["segmentBests"]} == {"tryvann", "calperates"}
    assert all(row["allMs"] == 0 for row in user["segmentBests"])
    profile = Path(user["routePrefs"]).parent
    assert profile.resolve().is_relative_to(mock.ipc)
    diary = profile / "Treningsdagbok"
    mock.call("manual", "300")
    started = mock.call("ride", "tryvann")
    assert "DrivTryvannLive" not in started["rideArgs"]
    key = Path((mock.ipc / "last-session.txt").read_text(encoding="utf-8-sig"))
    write(key, ".ready", "ready")
    mock.call("entered")
    # Joining at the summit must not credit earlier distance or an old lap.
    write(key, ".together", "1")
    stream = "".join(f"{i}|{i*6}|{i/10:.1f}|{i/3:.6f}|300|-1|-1|21.6|{300+i/10:.1f}|4|0|75|1|0|0|0\n"
                     for i in range(1, 31))
    write(key, ".stream", stream)
    write(key, ".done", "done")
    write(key, ".ride", "DRIV1|1|180|3|10|10|30|0")
    state = mock.call("returned")
    assert state["finished"] == key.name and state["diaryManual"][0]["assisted"]
    assert not next(c for c in state["routes"] if c["id"] == "tryvann")["done"]
    assert not state["records"] and not any(row["pb"] for row in state["powerCurve"])
    assert "Assistert distanse" in state["statsSummary"]
    assert evidence(mock.ipc, 300, 30, True) == key.name
    assert (diary / (key.name + ".fit")).is_file()
    mock.stop()

    # A synthetic physical-source fixture has measured zeros, independent
    # channel loss, one entirely missing second, and a seven-second pause.
    sensor = profile / ("tryvann_" + uuid.uuid4().hex)
    rows = []
    for i in range(1, 61):
        if i == 20:
            continue
        w = -1 if i == 13 else 0 if i == 14 else 180
        hr, rpm = (-1 if i == 11 else 161), (-1 if i == 12 else 0 if i == 14 else 91)
        rows.append(f"{i}|{6*i}|{i/10:.1f}|{i/3:.6f}|{w}|{rpm}|{hr}|21.6|{100+i/10:.1f}|4|0|75|1|0|{7 if i>30 else 0}|0\n")
    write(sensor, ".ready", "ready")
    write(sensor, ".together", "1")
    write(sensor, ".stream", "".join(rows))
    receipt = "DRIV1|0|360|6|20|0|60|1"
    write(sensor, ".ride", receipt)
    result = mock.start()
    assert len(result["diaryTrainer"]) == 1 and result["diaryTrainer"][0]["assisted"]
    assert len(result["diary"]) == 2 and not result["records"]
    check_stream(diary / sensor.name, manual=False)
    fit = (diary / sensor.name).with_suffix(".fit")
    original = fit.read_bytes()
    mock.stop()

    # Replay after a crash at finalization, including a renamed duplicate
    # on another route with the same GUID. No extra FIT, diary or career credit.
    for item in (sensor, profile / sensor.name.replace("tryvann_", "calperates_")):
        write(item, ".ready", "ready")
        write(item, ".ride", receipt)
    replay = mock.start()
    assert len(replay["diary"]) == 2 and len(list(diary.glob("*.fit"))) == 2
    assert fit.read_bytes() == original and not replay["records"]
    career = profile / "karriere-v1.xml"
    if career.is_file():
        xml = ET.parse(career).getroot()
        assert float(xml.attrib["metres"]) == 0 and not xml.findall("ride")
    mock.call("logout")
    other = mock.call("login", "B" * 16 + "|0")
    assert not other["diary"] and not other["records"]
    for action in ("stats", "fit"):
        mock.call(action, sensor.name, reject=True)
        mock.call(action, str(diary / sensor.name), reject=True)
    mock.stop()
    print("PASS assisted late arrival, synthetic source dropout, pause, no XP or PB, replay, account isolation")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--mock")
    mode.add_argument("--evidence", nargs="+")
    parser.add_argument("--work")
    parser.add_argument("--watts", type=int, nargs="+")
    parser.add_argument("--seconds", type=float, default=3600)
    parser.add_argument("--solo", action="store_true")
    args = parser.parse_args()
    if args.mock:
        if not args.work:
            parser.error("--mock requires --work")
        client = Mock(args.mock, args.work)
        try:
            exercise(client)
        finally:
            client.stop(crash=True)
    else:
        powers = args.watts or [None] * len(args.evidence)
        assert len(args.evidence) == len(powers)
        ids = {evidence(path, watts, args.seconds, not args.solo)
               for path, watts in zip(args.evidence, powers)}
        assert len(ids) == len(powers)
