"""Use Test-Update.ps1, which builds isolated signed fixtures and the Windows installer."""
import hashlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import subprocess
import sys
import threading
import time

root = Path(sys.argv[1]).resolve()
assert root.name.startswith("test-") and (root / "qa.pub").is_file()
install = root / "Empty folder"
app = install / "App"
exe = app / "DRIV-Unreal.exe"
branded = app / "Brostein.exe"
wrapper = app / "Start-Brostein.cmd"
setup = root / "Setup/Brostein-Setup.exe"
store = app / "DRIV-Spill"
slot = store / "U4"
pointer = store / "active-u4.json"
report = root / "fixture.txt"
env = dict(os.environ, DRIV_FIXTURE=str(report), DRIV_UPDATE_CHANNEL="stable")
manifest = json.loads((root / "good/stable.json").read_text())
message = next(x for x in manifest["files"] if x["path"] == "message.txt")
objects = []
mode = "good"


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        current = mode if mode in {"old", "limit", "escape", "bad", "wrong", "crash"} else "good"
        src = root / current / self.path[1:]
        if src.name not in {"stable.json", "stable.json.sig"}:
            if src.parent != root / current / "objects" or len(src.name) != 64:
                self.send_error(404)
                return
            objects.append((src.name, self.headers.get("Range")))
        if not src.is_file():
            self.send_error(404)
            return
        body = src.read_bytes()
        if mode == "sig" and src.name == "stable.json":
            body += b" "
        if mode == "corrupt" and src.name == message["sha256"]:
            body = b"!" * len(body)
        if "Range" in self.headers:
            start = int(self.headers["Range"].split("=")[1].split("-")[0])
            self.send_response(206)
            self.send_header("Content-Range", f"bytes {start}-{len(body)-1}/{len(body)}")
            body = body[start:]
        else:
            self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if mode == "cut" and src.name == message["sha256"]:
            body = body[:81920]
            self.close_connection = True
        self.wfile.write(body)

    def log_message(self, *_):
        pass


def run(program, *args, code=0):
    result = subprocess.run([str(program), *args], env=env, timeout=45,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    assert result.returncode == code, (result.returncode, args)


def boot(version, contains, *args):
    report.unlink(missing_ok=True)
    run(exe, "-RenderOffscreen", "-DrivHubTest=example with spaces", *args)
    lines = report.read_text(encoding="utf-8-sig").splitlines()
    assert lines[0] == version and contains in lines[1], lines
    assert "-DrivHubTest=example with spaces" in lines[3], lines
    print("PASS", mode, lines[0], lines[1], flush=True)
    return Path(lines[2])


install.mkdir()
run(setup, "--silent", "--dir", str(install))
assert branded.read_bytes() == exe.read_bytes() and wrapper.is_file()
run(exe, "--check")
assert boot("0.4.0.0", "Lokal") == slot
server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
env["DRIV_UPDATE_FEED"] = f"http://127.0.0.1:{server.server_port}/"
for mode, expected in [("sig", "signatur"), ("wrong", "kanal"), ("escape", "Ugyldig fil"),
                       ("old", "Eldre"), ("limit", "diskplass"), ("corrupt", "Kontrollsummen"),
                       ("cut", "Frakoblet")]:
    boot("0.4.0.0", expected)
    assert not pointer.exists()
partial = store / ".parts" / (message["sha256"] + ".part")
assert partial.stat().st_size == 81920
mode = "good"
objects.clear()
new = boot("0.4.1.0", "installert")
assert new != slot and (slot / "message.txt").read_text() == "starter"
assert objects == [(message["sha256"], "bytes=81920-")], objects
print("PASS resumed 81920 / 300000; one changed file", flush=True)
run(exe, "--check")
interrupted = json.loads(pointer.read_text())
interrupted["pending"] = True
pointer.write_text(json.dumps(interrupted), encoding="utf-8")
assert boot("0.4.0.0", "Gjenopprettet") == slot
new = boot("0.4.1.0", "reparert", "--repair")
print("PASS recovery after interrupted launcher switch", flush=True)
(new / "message.txt").write_bytes(b"broken")
run(exe, "--check", code=3)
run(branded, "--check", code=3)
new = boot("0.4.1.0", "reparert", "--repair")
assert hashlib.sha256((new / "message.txt").read_bytes()).hexdigest() == message["sha256"]
run(exe, "--check")
mode = "bad"
fake_ride = new / "Worlds/DRIV-Beta/DrivOslo/Binaries/Win64/DrivOslo-Win64-Shipping.exe"
before = pointer.read_bytes()
with subprocess.Popen([str(fake_ride), "--hold"], creationflags=subprocess.CREATE_NO_WINDOW) as game:
    try:
        time.sleep(0.3)
        run(exe, "--silent", code=23)
        run(setup, "--silent", "--dir", str(install), code=1)
        assert game.poll() is None and pointer.read_bytes() == before
        print("PASS live or paused game blocks replacement even without launcher", flush=True)
    finally:
        game.terminate()
assert boot("0.4.1.0", "Gjenopprettet") == new
assert boot("0.4.1.0", "avvist") == new
mode = "crash"
assert boot("0.4.1.0", "Gjenopprettet") == new
run(branded, "--check")
print("PASS failed game health check restores the last working game", flush=True)
server.shutdown()
server.server_close()
mode = "offline"
assert boot("0.4.1.0", "Frakoblet") == new
run(exe, "--check")
extra = app / "Unrelated.txt"
extra.write_text("keep")
run(app / "Avinstaller.exe", "--silent")
for _ in range(100):
    if not exe.exists() and not (app / ".driv-version").exists():
        break
    time.sleep(0.1)
assert not exe.exists() and not (new / "Launcher.exe").exists() and extra.read_text() == "keep"
assert not branded.exists() and not wrapper.exists()
print("PASS uninstall leaves unrelated content")
