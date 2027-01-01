"""Run one private Windows web installer against the corresponding release on loopback."""
import argparse
import json
import os
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import shutil
import subprocess
import threading


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("installer", type=Path)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("work", type=Path, help="New, disposable local directory")
    args = parser.parse_args()
    manifest = json.loads(args.manifest.read_bytes())
    objects = {x["sha256"]: x["size"] for x in manifest["files"]}
    first = manifest["files"][0]["sha256"]
    large = next(x["sha256"] for x in manifest["files"] if x["size"] >= 262144)
    home = args.work.resolve()
    home.mkdir(parents=True, exist_ok=False)
    destination = home / "Clean"
    app = destination / "App"
    profile = home / "IsolatedUser"
    profile.mkdir()
    diary = profile / "diary-test.txt"
    diary.write_text("unchanged")
    feed = args.manifest.resolve().parent / "objects"
    mode = "offline"
    requests = []

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *_):
            pass

        def do_GET(self):
            token = self.path.removeprefix("/objects/")
            if self.path != "/objects/" + token or token not in objects:
                self.send_error(404)
                return
            path = feed / token
            if not path.is_file() or path.resolve().parent != feed:
                self.send_error(404)
                return
            header = self.headers.get("Range", "")
            requests.append((token, header))
            if mode == "offline":
                self.send_error(503)
                return
            offset = int(header.split("=")[1].split("-")[0]) if header else 0
            size = objects[token]
            self.send_response(206 if header else 200)
            if header:
                self.send_header("Content-Range", f"bytes {offset}-{size-1}/{size}")
            self.send_header("Content-Length", str(size-offset))
            self.end_headers()
            with path.open("rb") as stream:
                stream.seek(offset)
                if mode == "corrupt" and token == first:
                    self.wfile.write(b"x" * (size - offset))
                elif mode == "cut" and token == large:
                    self.wfile.write(stream.read(131072))
                    self.close_connection = True
                else:
                    shutil.copyfileobj(stream, self.wfile, 262144)

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        env = dict(os.environ, DRIV_QA_HOME=str(profile), DRIV_UPDATE_FEED=f"http://127.0.0.1:{server.server_port}")

        def run(program, *args, expected=0):
            result = subprocess.run([str(program), *map(str, args)], env=env, timeout=600,
                                    creationflags=subprocess.CREATE_NO_WINDOW)
            assert result.returncode == expected, (result.returncode, args)
            assert diary.read_text() == "unchanged"

        def install(expect):
            requests.clear()
            run(args.installer, "--silent", "--dir", destination, expected=expect)
            assert not list(destination.glob("stage-*"))

        try:
            for mode in ("offline", "corrupt", "cut"):
                install(1)
                assert not app.exists() and requests
                print("PASS", mode, "leaves no incomplete app", flush=True)
            partial = next(destination.glob(".web-*/.parts/" + large + ".part"))
            assert partial.stat().st_size == 131072
            mode = "normal"
            install(0)
            assert requests[0] == (large, "bytes=131072-") and all(x[0] != first for x in requests)
            executable = app / "DRIV-Unreal.exe"
            branded = app / "Brostein.exe"
            assert branded.read_bytes() == executable.read_bytes() and (app / "Start-Brostein.cmd").is_file()
            run(branded, "--check")
            run(executable, "--check")
            assert (app / ".driv-version").read_text() == manifest["version"]
            print("PASS clean signed installation resumed at 131072 bytes, completed objects reused", flush=True)

            marker = app / ".driv-version"
            extra = app / "unknown-fixture.txt"
            extra.write_text("keep")
            marker.write_text("65535.0.0.0")
            install(1)
            assert not requests and marker.read_text() == "65535.0.0.0"
            print("PASS downgrade rejected without network", flush=True)
            marker.write_text(manifest["version"])
            affected = app / "DRIV-Spill" / "U4" / manifest["files"][0]["path"]
            affected.write_bytes(b"corrupt")
            run(executable, "--check", expected=3)
            mode = "offline"
            install(1)
            assert requests == [(first, "")] and extra.read_text() == "keep"
            assert affected.read_bytes() == b"corrupt"
            print("PASS interrupted repair does not alter existing app or profile", flush=True)
            mode = "normal"
            install(0)
            assert requests == [(first, "")] and (destination/"Previous"/extra.name).read_text() == "keep"
            assert (destination / "Previous" / branded.name).read_bytes() == branded.read_bytes()
            run(branded, "--check")
            run(executable, "--check")
            print("PASS repair fetched one damaged object and retained previous installation", flush=True)
        finally:
            server.shutdown()


if __name__ == "__main__":
    main()
