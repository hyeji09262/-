"""Loopback JSON monitor with explicit local game progression controls."""
import argparse
import json
import time
from pathlib import Path
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import webbrowser

ROOT = Path(__file__).resolve().parent
SNAPSHOT = ROOT / "runtime" / "world_monitor.json"
COMMAND = SNAPSHOT.with_name("world_monitor_command.txt")
MAX_BYTES = 2 * 1024 * 1024
QUESTS = {"prologue", "main1", "main2", "mia", "park", "after_park",
          "subway", "after_subway", "new_town", "cloud_quest2", "after_cloud",
          "amusement_park", "park_boss", "after_amusement"}


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        if self.path != "/api/control" or self.headers.get("Origin") != f"http://127.0.0.1:{self.server.server_port}" or self.headers.get("Host") != f"127.0.0.1:{self.server.server_port}":
            self.reply_json(403, {"error": "모니터 창에서만 조작할 수 있습니다."})
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if self.headers.get("Content-Type") != "application/json" or not 0 < length <= 256:
                raise ValueError("잘못된 요청입니다.")
            request = json.loads(self.rfile.read(length))
            if not isinstance(request, dict) or set(request) != {"session_id", "action", "value"}:
                raise ValueError("잘못된 요청입니다.")
            with SNAPSHOT.open("rb") as source:
                state = json.load(source)
            if str(request["session_id"]) != str(state.get("session_id")) or time.time() * 1000 - state["timestamp_ms"] > 5000:
                raise ValueError("실행 중인 게임과 연결한 뒤 다시 시도하세요.")
            action, value = request["action"], request["value"]
            if action == "level" and type(value) is int and 1 <= value <= 35:
                pass
            elif action == "gold" and type(value) is int and 0 <= value <= 1_000_000:
                pass
            elif action in ("health_potions", "mana_potions") and type(value) is int and 0 <= value <= 99:
                pass
            elif action == "quest" and isinstance(value, str) and value in QUESTS:
                pass
            else:
                raise ValueError("허용되지 않은 레벨, 퀘스트 또는 보유량입니다.")
            if COMMAND.exists():
                raise ValueError("이전 요청 처리 중입니다. 잠시 후 다시 시도하세요.")
            command_id = time.time_ns()
            temporary = COMMAND.with_suffix(".tmp")
            temporary.write_text(f"{command_id} {state['session_id']} {action} {value}\n", encoding="ascii")
            temporary.replace(COMMAND)
            self.reply_json(202, {"command_id": str(command_id)})
        except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as error:
            self.reply_json(400, {"error": str(error)})

    def do_GET(self):
        # Fixed allowlist: no arbitrary filesystem reads or directory browsing.
        route = self.path.split("?", 1)[0]
        if route == "/api/state":
            try:
                with SNAPSHOT.open("rb") as source:
                    payload = source.read(MAX_BYTES + 1)
                if len(payload) > MAX_BYTES:
                    raise ValueError("Snapshot too large")
                state = json.loads(payload)
                if not isinstance(state, dict) or state.get("schema_version") != 1:
                    raise ValueError("Unsupported schema")
                self.reply(200, payload, "application/json; charset=utf-8")
            except FileNotFoundError:
                self.reply_json(503, {"error": "게임 데이터를 기다리는 중입니다. 새 빌드로 게임을 실행하세요."})
            except (OSError, ValueError):
                self.reply_json(503, {"error": "스냅샷을 읽지 못했습니다. 다음 갱신에서 재시도합니다."})
        elif route in ("/", "/index.html"):
            self.reply(200, (ROOT / "index.html").read_bytes(), "text/html; charset=utf-8")
        else:
            self.reply_json(404, {"error": "Not found"})

    def reply_json(self, status, data):
        self.reply(status, json.dumps(data, ensure_ascii=False).encode("utf-8"), "application/json; charset=utf-8")

    def reply(self, status, payload, content_type):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(payload)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Security-Policy", "default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'")
        self.end_headers()
        self.wfile.write(payload)

    def log_message(self, *_):
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=18765)
    parser.add_argument("--no-browser", action="store_true")
    args = parser.parse_args()
    try:
        server = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    except OSError as error:
        raise SystemExit(f"포트 {args.port}를 사용할 수 없습니다. 이미 실행 중인 모니터를 닫으세요. ({error})") from error
    with server:
        url = f"http://127.0.0.1:{args.port}"
        print(f"World monitor: {url}\nSnapshot: {SNAPSHOT}\nStop: Ctrl+C", flush=True)
        if not args.no_browser:
            webbrowser.open_new(url)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
