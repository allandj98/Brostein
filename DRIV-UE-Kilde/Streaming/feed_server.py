"""Loopback-only DRIV QA feed. Serves the catalog and content-addressed blobs."""
import argparse
import json
import re
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit


def mode(path):
    if path and path.is_file():
        try:
            data = path.read_bytes()
            command = data.decode('utf-16' if data.startswith(b'\xff\xfe') else 'utf-8-sig')
            return command.strip().lower() or 'on'
        except (OSError, UnicodeError):
            pass
    return 'on'


class Feed(BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    server_version = 'DRIV-test'
    log_lock = threading.Lock()

    def log_message(self, *args):
        pass  # never record request headers or URLs

    def do_HEAD(self):
        self.send_object(False)

    def do_GET(self):
        self.send_object(True)

    def disconnect(self):
        self.close_connection = True
        try:
            self.connection.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass

    def send_object(self, body):
        settings = self.server.settings
        self.connection.settimeout(15)
        name = urlsplit(self.path).path.lstrip('/')
        if not re.fullmatch(r'(?:[0-9a-fA-F]{64}|catalog\.json(?:\.sig)?)', name):
            self.send_error(404)
            return
        path = settings.root / name
        control = mode(settings.control)
        start = time.time_ns() // 1000000
        status, offset, sent, complete = 200, 0, 0, False
        try:
            if control == 'off':
                status = 503
                self.send_error(status)
                return
            if not path.is_file() or path.resolve().parent != settings.root:
                status = 404
                self.send_error(status)
                return
            total = path.stat().st_size
            end = total - 1
            range_header = self.headers.get('Range')
            if range_header is not None:
                parts = re.fullmatch(r'bytes=(\d{1,20})-(\d{0,20})', range_header)
                if parts:
                    offset = int(parts[1])
                    if parts[2]:
                        end = min(end, int(parts[2]))
                if not parts or offset > end:
                    status = 416
                    self.send_response(status)
                    self.send_header('Content-Range', f'bytes */{total}')
                    self.send_header('Content-Length', '0')
                    self.end_headers()
                    return
                status = 206
            size = end - offset + 1
            self.send_response(status)
            self.send_header('Content-Type', 'application/octet-stream')
            self.send_header('Accept-Ranges', 'bytes')
            self.send_header('Cache-Control', 'no-store')
            self.send_header('Content-Length', str(size))
            if status == 206:
                self.send_header('Content-Range', f'bytes {offset}-{end}/{total}')
            self.end_headers()
            if not body:
                complete = True
                return
            with path.open('rb') as source:
                source.seek(offset)
                while sent < size:
                    current = mode(settings.control)
                    if current == 'off' or (current == 'drop' and sent >= 65536):
                        self.disconnect()
                        return
                    speed = int(current) if current.isdigit() and len(current) < 13 else 0
                    block = min(65536, max(1, speed // 10)) if speed else 65536
                    data = source.read(min(size-sent, block))
                    if not data:
                        self.disconnect()
                        return
                    if not sent and current == 'bad':
                        data = bytes([data[0] ^ 1]) + data[1:]
                    if speed:
                        time.sleep(len(data) / speed)
                    self.wfile.write(data)
                    sent += len(data)
            complete = sent == size
        except (OSError, TimeoutError):
            self.disconnect()
        finally:
            if settings.log:
                event = dict(start=start, end=time.time_ns() // 1000000, name=name,
                             method=self.command, status=status, offset=offset,
                             sent=sent, complete=complete, mode=control)
                with self.log_lock, settings.log.open('a', encoding='utf8') as f:
                    f.write(json.dumps(event, separators=(',', ':')) + '\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--port', type=int, default=48704)
    parser.add_argument('--control', type=Path, help='on / off / drop / bad / bytes per second per request')
    parser.add_argument('--log', type=Path, help='Optional JSON lines of bytes actually sent')
    cfg = parser.parse_args()
    cfg.root = cfg.root.resolve(strict=True)
    if not cfg.root.is_dir():
        parser.error('root must be a directory')
    if cfg.log and cfg.log.resolve().parent == cfg.root:
        parser.error('keep logs outside the feed')
    with ThreadingHTTPServer(('127.0.0.1', cfg.port), Feed) as server:
        server.settings = cfg
        print('DRIV QA: http://127.0.0.1:%d/' % server.server_port, flush=True)
        server.serve_forever()


if __name__ == '__main__':
    main()
