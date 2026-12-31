"""Restart a standalone Mock.exe in an isolated profile, with no UE or hardware.
Usage: python Test-Recovery.py <build>/QA/Service/Mock.exe <scratch-directory>.
"""
from pathlib import Path
import argparse
import json
import os
import subprocess
import time
import uuid
import xml.etree.ElementTree as ET


def write(base, suffix, value):
    path = base.with_suffix(suffix)
    path.write_bytes(value.encode("utf-8") if isinstance(value, str) else value)
    return path


def samples(start, end, trainer=False, after=False):
    cadence, pulse = (92, 170) if trainer else (-1, -1)
    block, paused = (1, 42) if after else (0, 0)
    return "".join(
        f"{s}|{s*6}|{s/10:.1f}|{s/3:.6f}|333|{cadence}|{pulse}|21.6|250|4|0|75|1|{block}|{paused}|0\n"
        for s in range(start, end+1)
    ).encode("ascii")


def receipt(seconds, trainer=False):
    return f"DRIV1|0|{seconds*6}|{seconds/10:.1f}|{seconds/3:.6f}|0|{seconds}|{int(trainer)}"


def interrupt(base, seconds, trainer=False, tail=b""):
    data = samples(1, seconds, trainer)
    snapshot = [
        "DRIV2", len(data), 333, seconds*6, int(time.time())-42, 6012,
        seconds, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75,
        seconds*6, seconds, 0, 0, 333*seconds, seconds/10, 0, 0, 0, 1, 0,
    ]
    assert len(snapshot) == 33
    lines = [
        receipt(seconds, trainer), "|".join(map(str, snapshot)),
        f"1|0|0|1|{seconds}|{333*seconds}|5|350", "-", "-", "-",
        f"0.000000,0.00000 {seconds}.000000,{seconds*6}.00000 ",
    ]
    write(base, ".ready", "ready\n")
    write(base, ".stream", data + tail)
    write(base, ".checkpoint", lines[0])
    write(base, ".resume", "\n".join(lines) + "\n")
    return data


class Mock:
    def __init__(self, exe, work):
        self.exe = Path(exe).resolve()
        if self.exe.name != "Mock.exe" or b"FakeClaimHandler" not in self.exe.read_bytes():
            raise RuntimeError("Only the isolated test executable with fake sign-in is supported.")
        self.ipc = Path(work).resolve() / ("recovery-" + uuid.uuid4().hex)
        self.ipc.mkdir(parents=True)
        print(self.ipc, flush=True)
        (self.ipc / "qa.local").write_text("1")
        (self.ipc / "parent.pid").write_text(str(os.getpid()))
        self.state = self.ipc / "state.json"
        self.command = self.ipc / "command.json"
        self.proc = None

    def start(self):
        assert self.proc is None and not self.command.exists()
        self.state.unlink(missing_ok=True)
        self.proc = subprocess.Popen([str(self.exe), str(self.ipc)],
                                     creationflags=subprocess.CREATE_NO_WINDOW)
        return self.call()

    def stop(self, crash=False):
        if not self.proc:
            return
        if self.proc.poll() is None:
            if crash:
                self.proc.terminate()
            else:
                self.call("close")
            code = self.proc.wait(timeout=15)
            assert crash or code == 0, code
        self.proc = None

    def call(self, action=None, value="", reject=False):
        if action:
            pending = self.ipc / "pending.txt"
            pending.write_text(json.dumps(dict(action=action, value=value)), encoding="utf-8")
            pending.rename(self.command)
        deadline = time.monotonic()+60
        while time.monotonic() < deadline:
            if self.state.exists() and not self.command.exists():
                try:
                    state = json.loads(self.state.read_text(encoding="utf-8-sig"))
                except OSError:
                    time.sleep(.03)
                    continue
                assert bool(state["error"]) == reject, (action, state.get("error"))
                return state
            if self.proc.poll() is not None:
                raise RuntimeError(f"Service exited during {action}")
            time.sleep(.04)
        raise TimeoutError(action)


def check_credit(profile, *rides):
    root = ET.parse(profile / "karriere-v1.xml").getroot()
    assert float(root.attrib["metres"]) == 6*sum(n for base, n in rides)
    assert sorted(x.text for x in root.findall("ride")) == sorted(base.name.split("_")[-1] for base, n in rides)


def exercise(mock):
    assert not mock.start()["login"]
    initial = mock.call("login", "A"*16+"|1")
    assert initial["remember"] and not initial["guest"] and not initial["diary"]
    profile = Path(initial["routePrefs"]).parent
    assert profile.resolve().is_relative_to(mock.ipc / "StandaloneQA" / "Profiles")
    diary = profile / "Treningsdagbok"
    mock.call("manual", "333")
    assert mock.call("ride", "tryvann|gravel")["riding"]
    first = Path((mock.ipc / "last-session.txt").read_text(encoding="utf-8-sig"))
    assert first.parent == profile
    write(first, ".ready", "ready")
    mock.call("entered")
    tail = samples(13, 14) + b"15|90|"
    data = interrupt(first, 12, tail=tail)
    mock.stop(crash=True)
    assert first.with_suffix(".manual").exists()
    # A newer invalid recovery should not mask the valid one. Nor can a
    # manual launch be reclassified by changing the source in its receipt.
    broken = profile / ("tryvann_" + uuid.uuid4().hex)
    interrupt(broken, 16)
    bad = broken.with_suffix(".resume")
    bad.write_text(bad.read_text().replace("|75|", "|nan|"))
    wrong = profile / ("tryvann_" + uuid.uuid4().hex)
    interrupt(wrong, 14, trainer=True)
    write(wrong, ".manual", "1")
    other = profile / ("tryvann_" + uuid.uuid4().hex)
    write(other, ".manual", "1")
    write(other, ".ready", "ready")
    write(other, ".ride", receipt(21, True))

    restored = mock.start()
    assert restored["remember"] and restored["resumeRoute"] == "tryvann"
    assert restored["resumeManual"] and restored["resumeGravel"] and restored["resumeWatts"] == 333
    assert restored["resumeMeters"] == 72 and not restored["diary"]
    assert not first.with_suffix(".ride").exists()
    # An unrelated account cannot discover or adopt a suspended session.
    mock.call("logout")
    other = mock.call("login", "B"*16+"|0")
    assert "resumeRoute" not in other and not other["diary"]
    mock.call("resume", reject=True)
    mock.call("saveInterrupted", reject=True)
    mock.call("logout")
    mock.call("login", "A"*15+"B|1")
    resumed = mock.call("resume")
    assert resumed["riding"] and "resumeRoute" not in resumed
    args = resumed["rideArgs"]
    for item in ("-DrivResume", "-DrivManualWatts=333", "-DrivGravel", str(first)):
        assert item in args, item
    assert "-DrivAutoStart" not in args and "-DrivSensorOnly" not in args
    assert first.with_suffix(".stream").read_bytes() == data
    backups = list(profile.glob(first.name + ".stream.*.tail"))
    assert len(backups) == 1 and backups[0].read_bytes() == tail
    mock.call("entered")
    full = data + samples(13, 21, after=True)
    write(first, ".stream", full)
    write(first, ".ride", receipt(21))
    state = mock.call("returned")
    assert state["finished"] == first.name and len(state["diaryManual"]) == 1 and not state["diaryTrainer"]
    assert state["laps"][0]["seconds"] == 21 and state["powerCurve"][2]["watts"] < 0
    assert (diary / (first.name + ".stream")).read_bytes() == full
    assert not first.with_suffix(".resume").exists()
    assert not first.with_suffix(".manual").exists()
    print("PASS malformed newer checkpoint skipped and manual receipt cannot become a trainer ride")
    check_credit(profile, (first, 0))
    mock.stop()
    print("PASS crash, account isolation, resume with original watts/surface, tail backup and continuous-effort boundaries", flush=True)

    # Simulate a trainer checkpoint saved without reconnecting the trainer.
    second = profile / ("tryvann_" + uuid.uuid4().hex)
    trainer = interrupt(second, 15, trainer=True, tail=b"16|96")
    state = mock.start()
    assert not state["resumeManual"] and state["resumeMeters"] == 90
    mock.call("resume", reject=True)
    state = mock.call("saveInterrupted")
    assert state["finished"] == second.name and "resumeRoute" not in state
    assert len(state["diaryTrainer"]) == len(state["diaryManual"]) == 1
    assert (diary / (second.name + ".stream")).read_bytes() == trainer
    assert not second.with_suffix(".resume").exists()
    mock.call("saveInterrupted", reject=True)
    check_credit(profile, (first, 0), (second, 15))
    mock.stop()
    # Replay the already-imported receipt after a simulated crash just
    # before deletion of the input file. The UUID must remain idempotent.
    write(second, ".ready", "ready")
    write(second, ".ride", receipt(15, True))
    replay = mock.start()
    assert len(replay["diary"]) == 2 and "resumeRoute" not in replay
    check_credit(profile, (first, 0), (second, 15))
    mock.stop()
    print("PASS archive without a trainer, separate sources, no duplicate credit on repeated command or receipt", flush=True)

    # Invalid headers, impossible byte counts and assisted runs are ignored.
    for case in ("short", "bad_header", "bad_watts", "short_stream", "assisted", "missing_ready"):
        key = profile / ("tryvann_" + uuid.uuid4().hex)
        data = interrupt(key, 7)
        raw = key.with_suffix(".resume").read_text()
        if case == "short":
            write(key, ".resume", raw.splitlines()[0])
        elif case == "bad_header":
            write(key, ".resume", raw.replace("DRIV2|", "INVALID|"))
        elif case == "bad_watts":
            write(key, ".resume", raw.replace("|333|", "|9901|"))
        elif case == "short_stream":
            write(key, ".stream", data[:-1])
        elif case == "assisted":
            write(key, ".assisted", "1")
        else:
            key.with_suffix(".ready").unlink()
    state = mock.start()
    assert "resumeRoute" not in state and len(state["diary"]) == 2
    mock.call("resume", reject=True)
    mock.call("saveInterrupted", reject=True)
    check_credit(profile, (first, 0), (second, 15))
    mock.stop()
    print("PASS malformed and incomplete checkpoints, assisted-session exclusion and restart without data loss")


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("mock")
    args.add_argument("work")
    paths = args.parse_args()
    service = Mock(paths.mock, paths.work)
    try:
        exercise(service)
    finally:
        service.stop(crash=True)
