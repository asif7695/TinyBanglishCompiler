from __future__ import annotations

import argparse
import json
import subprocess
import tempfile
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse


ROOT_DIR = Path(__file__).resolve().parents[1]
TINYC_BINARY = ROOT_DIR / "build" / "tinyc"


def _json_response(data: dict, status: int = 200) -> tuple[int, bytes]:
    return status, json.dumps(data, ensure_ascii=True).encode("utf-8")


def _load_examples() -> list[dict[str, str]]:
    examples: list[dict[str, str]] = []
    seen_names: set[str] = set()

    search_dirs = [ROOT_DIR, ROOT_DIR / "examples"]
    for directory in search_dirs:
        if not directory.exists():
            continue

        for path in sorted(directory.glob("*.tiny")):
            if path.stem in seen_names:
                continue
            seen_names.add(path.stem)
            examples.append({"name": path.stem, "source": path.read_text(encoding="utf-8")})

    return examples


def _run_compiler(source: str, run_after_compile: bool, stdin_data: str = "") -> dict:
    if not isinstance(source, str) or not source.strip():
        return {
            "ok": False,
            "errorType": "validation",
            "message": "Source text is required.",
            "stdout": "",
            "stderr": "",
            "exitCode": None,
        }

    if not TINYC_BINARY.exists():
        return {
            "ok": False,
            "errorType": "server",
            "message": f"Compiler binary not found at {TINYC_BINARY}",
            "stdout": "",
            "stderr": "",
            "exitCode": None,
        }

    with tempfile.TemporaryDirectory(prefix="tinybanglish-") as tmp_dir:
        tmp_path = Path(tmp_dir)
        source_path = tmp_path / "input.tiny"
        output_path = tmp_path / "output.c"
        source_path.write_text(source, encoding="utf-8")

        command = [str(TINYC_BINARY), str(source_path), "-o", str(output_path)]
        if run_after_compile:
            command.append("--run")

        try:
            completed = subprocess.run(
                command,
                cwd=ROOT_DIR,
                capture_output=True,
                text=True,
                input=stdin_data if run_after_compile else None,
                timeout=10,
                check=False,
            )
        except subprocess.TimeoutExpired:
            return {
                "ok": False,
                "errorType": "timeout",
                "message": "Compilation timed out.",
                "stdout": "",
                "stderr": "",
                "exitCode": None,
            }

        stdout = completed.stdout.strip()
        stderr = completed.stderr.strip()

        if completed.returncode != 0:
            error_type = "compiler"
            if "parse error:" in stderr:
                error_type = "parse"
            elif "semantic error:" in stderr:
                error_type = "semantic"
            elif "error:" in stderr.lower():
                error_type = "runtime"

            return {
                "ok": False,
                "errorType": error_type,
                "message": stderr.splitlines()[0] if stderr else "Compilation failed.",
                "stdout": stdout,
                "stderr": stderr,
                "exitCode": completed.returncode,
            }

        return {
            "ok": True,
            "stdout": stdout,
            "stderr": stderr,
            "exitCode": completed.returncode,
            "cOutput": output_path.read_text(encoding="utf-8") if output_path.exists() else "",
            "outputPath": str(output_path),
        }


class TinyBanglishHandler(BaseHTTPRequestHandler):
    server_version = "TinyBanglishHTTP/0.1"

    def _set_headers(self, status: int, content_type: str = "application/json") -> None:
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()

    def do_OPTIONS(self) -> None:  # noqa: N802
        self._set_headers(HTTPStatus.NO_CONTENT)

    def do_GET(self) -> None:  # noqa: N802
        parsed = urlparse(self.path)
        if parsed.path == "/health":
            status, payload = _json_response({"ok": True, "name": "TinyBanglish API"})
            self._set_headers(status)
            self.wfile.write(payload)
            return

        if parsed.path == "/examples":
            examples = _load_examples()
            status, payload = _json_response({"ok": True, "examples": examples})
            self._set_headers(status)
            self.wfile.write(payload)
            return

        status, payload = _json_response({"ok": False, "message": "Not found"}, 404)
        self._set_headers(status)
        self.wfile.write(payload)

    def do_POST(self) -> None:  # noqa: N802
        parsed = urlparse(self.path)
        if parsed.path != "/api/run":
            status, payload = _json_response({"ok": False, "message": "Not found"}, 404)
            self._set_headers(status)
            self.wfile.write(payload)
            return

        try:
            length = int(self.headers.get("Content-Length", "0"))
            body = self.rfile.read(length) if length > 0 else b"{}"
            payload = json.loads(body.decode("utf-8"))
        except (ValueError, json.JSONDecodeError):
            status, response = _json_response({"ok": False, "message": "Invalid JSON body."}, 400)
            self._set_headers(status)
            self.wfile.write(response)
            return

        source = payload.get("source", "")
        run_after_compile = bool(payload.get("run", True))
        stdin_data = payload.get("stdin", "")

        if not isinstance(source, str) or not source.strip():
            status, response = _json_response({"ok": False, "message": "Source text is required."}, 400)
            self._set_headers(status)
            self.wfile.write(response)
            return

        if not isinstance(stdin_data, str):
            status, response = _json_response({"ok": False, "message": "stdin must be a string."}, 400)
            self._set_headers(status)
            self.wfile.write(response)
            return

        result = _run_compiler(source, run_after_compile, stdin_data)
        status = HTTPStatus.OK if result.get("ok") else HTTPStatus.UNPROCESSABLE_ENTITY
        self._set_headers(status)
        self.wfile.write(json.dumps(result, ensure_ascii=True).encode("utf-8"))

    def log_message(self, format: str, *args) -> None:  # noqa: A003
        return


def main() -> None:
    parser = argparse.ArgumentParser(description="TinyBanglish backend API")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", default=8000, type=int)
    args = parser.parse_args()

    server = ThreadingHTTPServer((args.host, args.port), TinyBanglishHandler)
    print(f"TinyBanglish API listening on http://{args.host}:{args.port}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()