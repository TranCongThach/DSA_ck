"""Chạy tại máy demo với python3 web.py. Chỉ dùng thư viện chuẩn."""
import csv
import json
import os
import shutil
import subprocess
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Lock

ROOT = Path(__file__).resolve().parent
WEB = ROOT / "src/ui/web"
DATA = ROOT / "data/run/web"
BENCH = ROOT / "bench/results"
CSV_FILES = ("products.csv", "orders.csv", "order_items.csv", "recent.csv")
ADDRESS = ("127.0.0.1", 8765)
HOST = "%s:%d" % ADDRESS
LOCK = Lock()

# Không phục vụ cả thư mục repo qua HTTP.
FILES = {"/": WEB / "index.html", "/ute.png": ROOT / "src/ui/refs/Logo HCM-UTE_ 1.png"}
for asset in WEB.rglob("*"):
    if asset.is_file():
        FILES["/" + asset.relative_to(WEB).as_posix()] = asset
for name in CSV_FILES:
    FILES["/csv/" + name] = DATA / name
for name in ("ket_qua.csv", "ket_qua_ba_moc.csv"):
    FILES["/csv/" + name] = BENCH / name

TYPES = {".css": "text/css", ".js": "text/javascript", ".html": "text/html",
         ".png": "image/png", ".svg": "image/svg+xml", ".woff2": "font/woff2",
         ".ttf": "font/ttf", ".csv": "text/csv"}


def build():
    exe = ROOT / "build" / ("web_bridge.exe" if os.name == "nt" else "web_bridge")
    exe.parent.mkdir(exist_ok=True)
    src = ["src/ui/web_bridge.cpp", "src/core/engine.cpp", "src/storage/csv_storage.cpp"]
    dependencies = [ROOT / f for f in src] + list((ROOT / "src").rglob("*.h"))
    if not exe.exists() or any(f.stat().st_mtime > exe.stat().st_mtime for f in dependencies):
        print("Building C++ engine...", flush=True)
        subprocess.run(["g++", "-std=c++14", "-O2", "-Wall", "-Wextra", *src, "-o", str(exe)],
                       cwd=ROOT, check=True)
    return exe


class Handler(BaseHTTPRequestHandler):
    def reply(self, data, status=200, mime="application/json"):
        if not isinstance(data, bytes):
            data = json.dumps(data, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Security-Policy",
                         "default-src 'self'; style-src 'self' 'unsafe-inline'; object-src 'none'; "
                         "frame-ancestors 'none'; base-uri 'none'; form-action 'self'")
        self.send_header("Cache-Control", "no-store")
        if mime == "text/csv":
            self.send_header("Content-Disposition", "attachment")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.headers.get("Host") != HOST:
            return self.reply({}, 403)
        try:
            if self.path == "/api/bench":
                result = {}
                for suffix in ("", "_ba_moc"):
                    with (BENCH / ("ket_qua" + suffix + ".csv")).open(encoding="utf-8-sig") as f:
                        result[suffix or "base"] = list(csv.DictReader(f))
                return self.reply(result)
            path = FILES.get(self.path)
            if path:
                with LOCK:
                    content = path.read_bytes()
                return self.reply(content, mime=TYPES.get(path.suffix, "text/plain"))
        except OSError:
            pass
        self.reply({"error": "Không tìm thấy tệp."}, 404)

    def do_POST(self):
        if (self.path != "/api" or self.headers.get("Host") != HOST
                or self.headers.get("Origin") != "http://" + HOST
                or self.headers.get_content_type() != "application/json"):
            return self.reply({}, 403)
        try:
            size = int(self.headers.get("Content-Length", 0))
            if not 0 < size <= 1024 * 1024:
                raise ValueError
            args = json.loads(self.rfile.read(size))
            if not isinstance(args, list) or not args:
                raise ValueError
            if any(not isinstance(s, str) or not s or any(ord(c) < 32 for c in s) for s in args):
                raise ValueError
            # Một Engine duy nhất. Ghép đúng mỗi lệnh với một dòng kết quả.
            with LOCK:
                engine = self.server.engine
                engine.stdin.write(("\t".join(args) + "\n").encode())
                engine.stdin.flush()
                response = engine.stdout.readline()
            if not response:
                raise BrokenPipeError
        except (ValueError, RecursionError):
            return self.reply({"error": "Dữ liệu đầu vào không hợp lệ."}, 400)
        except OSError:
            return self.reply({"error": "Mất kết nối C++. Hãy chạy lại web.py."}, 503)
        self.reply(response)


def main():
    with ThreadingHTTPServer(ADDRESS, Handler) as server:
        exe = build()
        if not DATA.exists():
            shutil.copytree(ROOT / "data/mau", DATA)
        with subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                              cwd=ROOT) as engine:
            server.engine = engine
            if engine.stdout.readline().strip() != b"READY":
                raise SystemExit("Cannot load data/run/web")
            print("http://" + HOST, flush=True)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
            finally:
                engine.stdin.close()


if __name__ == "__main__":
    main()
