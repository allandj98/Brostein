"""Exercise the packaged diary through production IPC in a new, disposable profile.
Run with Python 3 and fitdecode, e.g. python Test-Diary.py Service.exe C:\\Temp\\QA.
"""
from collections import defaultdict
from datetime import datetime, timezone
from pathlib import Path
import argparse
import json
import os
import subprocess
import time
import uuid

import fitdecode


def verify_fit(path):
    rows = defaultdict(list)
    with fitdecode.FitReader(path, check_crc=fitdecode.CrcCheck.RAISE,
                            error_handling=fitdecode.ErrorHandling.RAISE) as reader:
        for row in reader:
            if isinstance(row, fitdecode.FitDefinitionMessage):
                for field in row.field_defs:
                    assert field.field is not None and field.field.base_type == field.base_type
            if isinstance(row, fitdecode.FitDataMessage):
                rows[row.name].append({f.name: f.value for f in row})
    session, = rows["session"]
    activity, = rows["activity"]
    assert rows["file_id"][0]["type"] == "activity"
    assert session["sport"] == "cycling" and session["sub_sport"] == "virtual_activity"
    assert session["num_laps"] == len(rows["lap"])
    assert activity["total_timer_time"] == session["total_timer_time"]
    for field in ["total_distance", "total_timer_time", "total_elapsed_time", "total_ascent", "total_calories"]:
        assert abs(sum(item[field] for item in rows["lap"]) - session[field]) < .01
    stamp = session["start_time"]
    for i, lap in enumerate(rows["lap"]):
        assert lap["message_index"] == i and lap["start_time"] == stamp
        stamp = lap["timestamp"]
    assert stamp == session["timestamp"]
    stamps = [item["timestamp"] for item in rows["record"]]
    assert all(a < b for a, b in zip(stamps, stamps[1:]))
    assert stamps[0] == session["start_time"] and stamps[-1] == stamp
    assert rows["record"][-1]["distance"] == session["total_distance"]
    return rows


def exercise(exe, folder):
    ipc = Path(folder).resolve() / ("diary-" + uuid.uuid4().hex)
    ipc.mkdir(parents=True)
    print(ipc)
    (ipc / "qa.local").write_text("1")
    (ipc / "parent.pid").write_text(str(os.getpid()))
    proc = subprocess.Popen([str(Path(exe).resolve()), str(ipc)],
                            creationflags=subprocess.CREATE_NO_WINDOW)
    command = ipc / "command.json"
    state_file = ipc / "state.json"

    def call(action=None, value="", reject=False):
        if action:
            pending = ipc / "pending.txt"
            pending.write_text(json.dumps(dict(action=action, value=value)), encoding="utf-8")
            pending.rename(command)
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            if state_file.exists() and not command.exists():
                try:
                    state = json.loads(state_file.read_text(encoding="utf-8-sig"))
                except OSError:
                    continue
                assert bool(state["error"]) == reject, (action, state["error"])
                return state
            if proc.poll() is not None:
                raise RuntimeError("Service exited during " + str(action))
            time.sleep(.025)
        raise TimeoutError(action)

    try:
        assert not call()["login"]
        guest = call("guest")
        assert guest["guest"] and not guest["diary"]
        diary = Path(guest["routePrefs"]).parent / "Treningsdagbok"
        assert diary.resolve().is_relative_to(ipc)
        diary.mkdir(exist_ok=True)
        ticks = int((datetime.now(timezone.utc).timestamp() + 62135596800) * 10000000)

        def tour(age, trainer, legs, pause_after=None, legacy=False, route="hamar-gasbu"):
            name = route + "_" + uuid.uuid4().hex
            n = 0
            with (diary / (name + ".stream")).open("w", encoding="utf-8") as stream:
                for number, length, watts in legs:
                    for i in range(length):
                        n += 1
                        paused = int(pause_after is not None and n > pause_after)
                        final = int(number > 0 and i == length-1)
                        suffix = "" if legacy else f"|{number}|{paused}|{paused*12}|{final}"
                        rpm, bpm = (91, 164) if trainer else (-1, -1)
                        stream.write(f"{n}|{n*8}|{n/10:.1f}|{n/4:.2f}|{watts}|{rpm}|{bpm}|28.8|320|4|0|90{suffix}\n")
            stamp = ticks - age*86400*10000000
            data = f"DRIV1|0|{n*8}|{n/10:.1f}|{n/4:.2f}|0|{n}|{int(trainer)}|{stamp}|90|Landevei"
            (diary / (name + ".tour")).write_text(data, encoding="utf-8")
            return name

        for age, level, duration in [(4, 410, 550), (3, 420, 610)]:
            tour(age, True, [(1, duration, level)])
        manual = tour(2, False, [(1, 401, 999)])
        durations = [600, 605, 590, 585, 595]
        legs = [(0, 120, 150)]
        for j, duration in enumerate(durations):
            legs.extend([(j+1, duration, 350+j), (0, 60, 100)])
        ride = tour(1, True, legs, pause_after=310)
        state = call("stats", ride)
        assert len(state["diaryManual"]) == 1 and len(state["diaryTrainer"]) == 3
        assert [x["seconds"] for x in state["laps"]] == durations
        assert all(x["finished"] for x in state["laps"])
        assert [x["time"] for x in state["comparison"]] == ["09:45,00", "10:10,00", "09:10,00"]
        assert state["comparison"][1]["delta"].endswith("00:25,00")
        assert state["powerCurve"][1]["best"] == 420 and state["powerCurve"][1]["watts"] == 354
        assert state["diaryFtp"] == 350
        assert state["zones"][3]["seconds"] == sum(durations)
        assert sum(x["seconds"] for x in state["zones"]) == sum(durations)+420
        call("diaryftp", "0", reject=True)
        assert call("diaryftp", "300")["zones"][4]["seconds"] == sum(durations)
        rows = verify_fit(call("fit", ride)["fitPath"])
        assert [lap["total_timer_time"] for lap in rows["lap"] if lap["intensity"] == "interval"] == durations
        assert rows["session"][0]["total_elapsed_time"] == sum(durations)+432
        assert [event["event_type"] for event in rows["event"]] == ["start", "stop", "start", "stop_all"]
        assert (rows["event"][2]["timestamp"]-rows["event"][1]["timestamp"]).total_seconds() == 12
        assert rows["session"][0]["avg_heart_rate"] == 164
        print("PASS five efforts, timed returns, comparison, source-specific best, FTP, duration and FIT timer events")
        state = call("stats", manual)
        assert state["powerCurve"][1]["watts"] == 999
        assert all(p["best"] == -1 and not p["pb"] for p in state["powerCurve"])
        assert not (diary / (manual + ".curve1")).exists()
        assert not state["records"]
        assert len(state["comparison"]) == 1 and not state["statsTrainer"]
        rows = verify_fit(call("fit", manual)["fitPath"])
        assert all(x["heart_rate"] is None and x["cadence"] is None for x in rows["record"])
        paused = tour(0, False, [(0, 6, 500), (0, 5, 0)], pause_after=3, route="tryvann")
        state = call("stats", paused)
        assert state["powerCurve"][1]["watts"] == 300
        assert state["zones"][0]["seconds"] == 5
        assert state["diaryFtp"] == 300
        legacy = tour(9, False, [(0, 67, 233)], legacy=True, route="tryvann")
        assert call("stats", legacy)["powerCurve"][4]["watts"] == 233
        rows = verify_fit(call("fit", legacy)["fitPath"])
        assert rows["session"][0]["total_elapsed_time"] == 67
        # No interpolation across a missing sample.
        old = diary / (legacy + ".stream")
        rows = old.read_text().splitlines()
        old.write_text("\n".join(rows[:30] + rows[31:]))
        assert call("stats", legacy)["powerCurve"][4]["watts"] < 0
        print("PASS missing sensors, manual FIT, pause-blocked peak, coasting, old streams and gaps")
        # Split boundaries and checkpoints need not coincide with integer
        # seconds. A peak can begin (or end) inside one of these fragments.
        split = tour(6, True, [(1, 6, 200)], route="tryvann")
        samples = [
            (.25, 0, 0, 0), (1, 450, 1, 0), (2, 450, 1, 0),
            (3, 450, 1, 0), (4, 450, 1, 0), (4.75, 450, 1, 0),
            (5, 450, 1, 0), (5.25, 450, 1, 1), (6, 0, 0, 0),
        ]
        with (diary / (split + ".stream")).open("w", encoding="utf-8") as file:
            for stamp, watts, index, complete in samples:
                file.write(f"{stamp}|{stamp*8}|{stamp/10}|{stamp/4}|{watts}|91|164|28.8|320|4|0|90|{index}|0|0|{complete}\n")
        state = call("stats", split)
        assert state["powerCurve"][1]["watts"] == 450
        assert state["laps"][0]["seconds"] == 5
        rows = verify_fit(call("fit", split)["fitPath"])
        assert len(rows["record"]) == 7
        assert [lap["total_timer_time"] for lap in rows["lap"]] == [.25, 5, .75]
        assert [x["power"] for x in rows["record"]] == [None, 338, 450, 450, 450, 450, 113]
        print("PASS fractional splits, rolling-window boundaries and time-weighted FIT records")
        # 20 min progressive warmup, 5 x 5 min at 420 W separated by
        # four 3 min recoveries at 150 W, 15 min cooldown. A route finish
        # inside the second step must not split a programmed lap.
        plan = [(0,1200,200,200)]
        for j in range(5):
            plan.append((1,300,418+j,420))
            if j != 4:
                plan.append((2,180,150,150))
        plan.append((4,900,130,130))
        total = sum(d for kind,d,w,goal in plan)
        assert total == 4320
        name = tour(11, True, [(i,d,w) for i,(kind,d,w,goal) in enumerate(plan,1)])
        record = diary / (name + ".stream")
        n = 0
        with record.open("w", encoding="utf-8") as out:
            for i,(kind,d,w,goal) in enumerate(plan,1):
                for j in range(d):
                    n += 1
                    paused = int(n>1400)
                    hr = 131 if kind!=1 else 170+j%5
                    target = goal if i!=1 else 150+100*j/(d-1)
                    raw = (f"{n}|{n*8}|{n/10}|{n/4}|{w}|90|{hr}|28.8|320|4|{int(n>1350)}|90"
                           f"|{i}|{paused}|{paused*12}|0|{kind}|{round(target)}|{100*n/total:.5f}|350")
                    if n==1:
                        raw += "|190|248|310|365|410|530|135|148|166|180"
                    out.write(raw+"\n")
        state = call("stats",name)
        assert state["structured"] and state["progress"].startswith("100")
        assert state["diaryFtp"]==350
        assert [x["kind"] for x in state["laps"]]==[p[0] for p in plan]
        assert [x["seconds"] for x in state["laps"]]==[p[1] for p in plan]
        assert state["laps"][0]["target"]==200 and state["laps"][1]["target"]==420
        assert "+1 W" in state["laps"][3]["delta"] and "174 bpm" in state["laps"][1]["meta"]
        assert state["zones"][5]["seconds"]==1500 and state["hrZones"][3]["seconds"]==1500
        rows = verify_fit(call("fit", name)["fitPath"])
        assert rows["workout"][0]["num_valid_steps"]==11
        assert [row["wkt_step_index"] for row in rows["lap"]]==list(range(11))
        assert rows["lap"][1]["max_heart_rate"]==174 and rows["lap"][1]["max_cadence"]==90
        assert [row["intensity"] for row in rows["lap"]]==["warmup"]+["interval","recovery"]*4+["interval","cooldown"]
        assert len(rows["workout_step"])==11
        assert rows["workout_step"][1]["target_type"]=="power"
        assert 1420 in rows["workout_step"][1].values()
        session = rows["session"][0]
        assert session["threshold_power"]==350
        assert session["total_timer_time"]==4320 and session["total_elapsed_time"]==4332
        assert abs(session["intensity_factor"]-session["normalized_power"]/350)<.003
        assert abs(session["training_stress_score"]-session["intensity_factor"]**2*120)<.2
        print("PASS 72 min planned workout, warmup ramp, 5 x 5, automatic laps across route finish, pause, custom zones, FIT steps, IF and TSS")
        # Partial completion stays partial. Absence of a target or sensor
        # must produce an invalid sentinel in the FIT, not a fabricated zero.
        name = tour(12,False,[(1,30,250)])
        record = diary / (name + ".stream")
        lines = [row+"|5|-1|37.5|250" for row in record.read_text().splitlines()]
        record.write_text("\n".join(lines))
        state = call("stats",name)
        assert state["laps"][0]["target"] is None and state["progress"].startswith("37")
        rows = verify_fit(call("fit",name)["fitPath"])
        assert rows["workout_step"][0]["target_type"]=="open"
        assert rows["lap"][0]["max_heart_rate"] is None and rows["lap"][0]["max_cadence"] is None
        assert rows["session"][0]["intensity_factor"]==1
        print("PASS incomplete workout, manual free-riding, no target or missing sensor leakage")
        call("logout")
        assert not diary.exists()
        assert not call("guest")["diary"]
        call("close")
        assert proc.wait(timeout=10) == 0
    finally:
        if proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=10)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("service")
    parser.add_argument("work")
    args = parser.parse_args()
    exercise(args.service, args.work)
