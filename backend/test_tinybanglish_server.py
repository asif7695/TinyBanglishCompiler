from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import tinybanglish_server as server


class TinyBanglishServerTests(unittest.TestCase):
    def test_success_payload(self) -> None:
        with tempfile.TemporaryDirectory() as tmp_dir:
            tmp_path = Path(tmp_dir)
            binary = tmp_path / "tinyc"
            binary.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
            binary.chmod(0o755)

            with mock.patch.object(server, "TINYC_BINARY", binary):
                result = server._run_compiler("dekhao 1;", True)

        self.assertTrue(result["ok"])
        self.assertEqual(result["exitCode"], 0)

    def test_missing_source_rejected(self) -> None:
        self.assertFalse(server._run_compiler("", True)["ok"])

    def test_json_helper(self) -> None:
        status, payload = server._json_response({"ok": True})
        self.assertEqual(status, 200)
        self.assertEqual(json.loads(payload.decode("utf-8")), {"ok": True})

    def test_load_examples_reads_root_and_examples_dir(self) -> None:
        with tempfile.TemporaryDirectory() as tmp_dir:
            root = Path(tmp_dir)
            (root / "examples").mkdir(parents=True)

            (root / "alpha.tiny").write_text("dekhao 1;", encoding="utf-8")
            (root / "examples" / "beta.tiny").write_text("dekhao 2;", encoding="utf-8")

            with mock.patch.object(server, "ROOT_DIR", root):
                result = server._load_examples()

        names = {item["name"] for item in result}
        self.assertEqual(names, {"alpha", "beta"})

    def test_load_examples_deduplicates_by_stem(self) -> None:
        with tempfile.TemporaryDirectory() as tmp_dir:
            root = Path(tmp_dir)
            (root / "examples").mkdir(parents=True)

            (root / "same.tiny").write_text("dekhao 1;", encoding="utf-8")
            (root / "examples" / "same.tiny").write_text("dekhao 2;", encoding="utf-8")

            with mock.patch.object(server, "ROOT_DIR", root):
                result = server._load_examples()

        self.assertEqual(len(result), 1)
        self.assertEqual(result[0]["name"], "same")
        self.assertEqual(result[0]["source"], "dekhao 1;")


if __name__ == "__main__":
    unittest.main()