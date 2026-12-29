#!/usr/bin/env python3
"""Tests for scripts/convert-hf-gguf.py naming, fragment output, and disk-safe flow."""
import contextlib
import hashlib
import importlib.util
import io
import json
import stat
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

SCRIPT = Path(__file__).resolve().parents[1] / "convert-hf-gguf.py"
SPEC = importlib.util.spec_from_file_location("convert_hf_gguf", SCRIPT)
conv = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(conv)


class NamingTest(unittest.TestCase):
    def test_quant_file_carries_separator(self):
        self.assertEqual(
            conv.quant_file_name("Yandex-8B-WMT26", "q8_0"),
            "Yandex-8B-WMT26-Q8_0.gguf")
        self.assertEqual(
            conv.quant_file_name("Yandex-8B-WMT26", "q8_0", "."),
            "Yandex-8B-WMT26.Q8_0.gguf")
        self.assertEqual(
            conv.quant_file_name("Yandex-8B-WMT26", "q4_k_m", "."),
            "Yandex-8B-WMT26.Q4_K_M.gguf")


class FragmentTest(unittest.TestCase):
    def test_fragment_carries_ids_files_and_digests(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            q8 = root / "Yandex-8B-WMT26.Q8_0.gguf"
            q4 = root / "Yandex-8B-WMT26.Q4_K_M.gguf"
            q8.write_bytes(b"q8data")
            q4.write_bytes(b"q4")
            doc = json.loads(conv.fragment([("q8_0", q8), ("q4_k_m", q4)]))

        self.assertEqual([item["id"] for item in doc["quants"]], ["q8_0", "q4_k_m"])
        self.assertEqual(doc["quants"][0]["file"], "Yandex-8B-WMT26.Q8_0.gguf")
        self.assertEqual(doc["quants"][0]["sha256"], hashlib.sha256(b"q8data").hexdigest())
        self.assertEqual(doc["quants"][0]["sizeBytes"], 6)
        self.assertEqual(doc["quants"][1]["sha256"], hashlib.sha256(b"q4").hexdigest())
        self.assertEqual(doc["quants"][1]["sizeBytes"], 2)
        self.assertNotIn("mmproj", doc)


class VenvTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name)
        self.commands = []

    def fake_run(self, cmd):
        cmd = [str(c) for c in cmd]
        self.commands.append(cmd)
        if cmd[1:3] == ["-m", "venv"]:
            Path(cmd[3]).mkdir(parents=True, exist_ok=True)

    def test_installs_dependencies_and_writes_marker(self):
        with mock.patch.object(conv, "run", self.fake_run):
            conv.venv_python(self.work)
        marker = (self.work / "venv" / ".deps-installed").read_text(encoding="utf-8")
        self.assertEqual(set(marker.split()), set(conv.VENV_PACKAGES))

    def test_reuses_venv_with_matching_marker(self):
        venv = self.work / "venv"
        venv.mkdir(parents=True)
        (venv / ".deps-installed").write_text("\n".join(conv.VENV_PACKAGES) + "\n",
                                             encoding="utf-8")
        with mock.patch.object(conv, "run", self.fake_run):
            conv.venv_python(self.work)
        self.assertEqual(self.commands, [])


class ConversionFlowTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.work = self.root / "work"
        self.out = self.root / "out"
        self.model_dir = self.root / "local-model"
        self.model_dir.mkdir(parents=True)
        self.llamacpp_dir = self.root / "llama.cpp"
        self.llamacpp_dir.mkdir(parents=True)
        self.quant_bin = self.root / "llama-quantize"
        self.quant_bin.write_text("#!/bin/sh\n", encoding="utf-8")
        self.quant_bin.chmod(self.quant_bin.stat().st_mode | stat.S_IXUSR)
        self.fragment = self.root / "fragment.json"

    def test_local_model_dir_quantize_bin_and_disk_safe_order(self):
        events = []
        intermediate_path = conv.intermediate(self.out / "Yandex-8B-WMT26-bf16.gguf")

        def fake_run(cmd):
            cmd = [str(c) for c in cmd]
            if "--outfile" in cmd:
                outtype = cmd[cmd.index("--outtype") + 1]
                target = Path(cmd[cmd.index("--outfile") + 1])
                events.append(("convert", outtype, intermediate_path.exists()))
                target.write_bytes(f"converted-{outtype}".encode("utf-8"))
            elif Path(cmd[0]) == self.quant_bin:
                src = Path(cmd[1])
                dst = Path(cmd[2])
                qtype = cmd[3]
                self.assertEqual(src, intermediate_path)
                self.assertTrue(src.exists())
                events.append(("quantize", qtype, src.exists()))
                dst.write_bytes(f"quantized-{qtype}".encode("utf-8"))
            else:
                raise AssertionError(f"unexpected command: {cmd}")

        argv = [
            "convert-hf-gguf.py",
            "yandex/Yandex-8B-WMT26",
            "--model-dir", str(self.model_dir),
            "--quantize-bin", str(self.quant_bin),
            "--llamacpp-dir", str(self.llamacpp_dir),
            "--outtype", "bf16",
            "--quants", "q8_0,q4_k_m",
            "--file-separator", ".",
            "--work", str(self.work),
            "--out", str(self.out),
            "--fragment-out", str(self.fragment),
        ]

        stdout = io.StringIO()
        with mock.patch.object(sys, "argv", argv), \
                mock.patch.object(conv, "venv_python", return_value=Path(sys.executable)), \
                mock.patch.object(conv, "download") as mock_download, \
                mock.patch.object(conv, "ensure_quantize") as mock_ensure_quantize, \
                mock.patch.object(conv, "run", side_effect=fake_run), \
                contextlib.redirect_stdout(stdout):
            conv.main()

        mock_download.assert_not_called()
        mock_ensure_quantize.assert_not_called()
        self.assertEqual(events, [
            ("convert", "bf16", False),
            ("quantize", "Q4_K_M", True),
            ("convert", "q8_0", False),
        ])
        self.assertFalse(intermediate_path.exists())
        self.assertTrue((self.out / "Yandex-8B-WMT26.Q8_0.gguf").exists())
        self.assertTrue((self.out / "Yandex-8B-WMT26.Q4_K_M.gguf").exists())

        doc = json.loads(self.fragment.read_text(encoding="utf-8"))
        self.assertEqual([q["id"] for q in doc["quants"]], ["q8_0", "q4_k_m"])
        self.assertEqual([q["file"] for q in doc["quants"]], [
            "Yandex-8B-WMT26.Q8_0.gguf",
            "Yandex-8B-WMT26.Q4_K_M.gguf",
        ])

    def test_discard_intermediates_removes_bf16_and_f16(self):
        self.out.mkdir(parents=True, exist_ok=True)
        f16 = conv.intermediate(self.out / "Model-f16.gguf")
        bf16 = conv.intermediate(self.out / "Model-bf16.gguf")
        f16.write_bytes(b"x")
        bf16.write_bytes(b"y")
        conv.discard_intermediates(self.out, "Model")
        self.assertFalse(f16.exists())
        self.assertFalse(bf16.exists())


if __name__ == "__main__":
    unittest.main()
