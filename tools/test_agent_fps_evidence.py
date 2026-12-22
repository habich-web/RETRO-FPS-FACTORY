from pathlib import Path
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import unittest
from zipfile import ZipFile

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))
from summarize_fps_benchmark import summarize
from verify_fps_evidence import validate


class TestFpsEvidence(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.reports = Path(temp.name)
        self.csv = self.reports / "retro_fps_sector_fps.csv"
        self.summary = self.reports / "fps_summary.json"
        self.log = self.reports / "fps_benchmark_stdout.log"
        self.distribution = self.reports / "fps_frame_distribution.txt"

    def mark_fresh(self):
        # Windows filesystem timestamps can be slightly ahead of time.time()
        # immediately after a fixture write. Make fresh inputs unambiguous.
        stamp = time.time() - 2
        for path in (self.csv, self.summary, self.log, self.distribution,
                     self.reports / "fps_device_info.txt"):
            if path.is_file():
                os.utime(path, (stamp, stamp))

    def verify_fixture(self, *, extract=False):
        self.mark_fresh()
        return validate(self.reports, extract=extract)

    def prepare(self, count=60):
        self.csv.write_text(
            "elapsed_s,frames,average_fps,average_render_submit_ms,average_swap_wait_ms\n"
            + f"5,{count},{count/5},1,0\n"*5, encoding="utf-8"
        )
        self.summary.write_text(json.dumps(summarize(self.csv)), encoding="utf-8")
        self.set_log(count * 5)

    def set_log(self, frames, repeat=1):
        tail = ("unavailable" if frames < 100
                else f"30.000000 slowest_frames={(frames + 99)//100}")
        self.log.write_text(
            (f"FPS_FRAME_DISTRIBUTION: frames={frames} median_ms=16.000000 "
             f"p95_ms=30.000000 one_percent_low_fps={tail}\n")*repeat, encoding="utf-8"
        )

    def launcher_step(self):
        self.mark_fresh()
        return subprocess.run([sys.executable, str(TOOLS / "verify_fps_evidence.py"),
                               str(self.reports)], capture_output=True, text=True)

    def test_match_and_changed_packaging_input(self):
        self.prepare()
        result = self.launcher_step()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.verify_fixture(), (5, 300))
        self.distribution.write_text(self.distribution.read_text().replace("16.000000", "15.000000"))
        with self.assertRaisesRegex(ValueError, "differs from the benchmark log"):
            self.verify_fixture()

    def test_fresh_mismatched_counts(self):
        self.prepare()
        self.set_log(600)
        result = self.launcher_step()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("distribution=600, CSV=300, summary=300", result.stderr)
        self.assertFalse(self.distribution.exists())
        self.set_log(300)
        self.summary.write_text(json.dumps({**summarize(self.csv), "frames": 600}))
        with self.assertRaisesRegex(ValueError, "distribution=300, CSV=300, summary=600"):
            self.verify_fixture(extract=True)

    def test_zip_entry_point_rejects_mismatched_fresh_evidence(self):
        self.reports = self.reports / "reports"
        self.reports.mkdir()
        self.csv, self.summary, self.log, self.distribution = (
            self.reports / p.name for p in (self.csv, self.summary, self.log, self.distribution))
        fixture_root = self.reports.parent
        tools = fixture_root / "tools"
        tools.mkdir()
        for name in ("package_cathedral_evidence.py", "verify_fps_evidence.py",
                     "verify_auto_fps.py", "summarize_fps_benchmark.py"):
            shutil.copyfile(TOOLS / name, tools / name)
        (fixture_root / "VERSION").write_text("test")
        source = self.reports / "cathedral_visual"
        source.mkdir()
        images = ["cathedral_quick_latest.bmp", "cathedral_room27_junction.bmp",
                  "cathedral_room39_junction.bmp", "cathedral_spatial_diagnostics.json"]
        for name in images:
            (source / name).write_text("fixture")
        (source / "cathedral_multiview_manifest.json").write_text(json.dumps({
            "surface_owner_probes": [{"image": name, "ok": True} for name in images]}))
        (source / "cathedral_green_owner_attribution.json").write_text(json.dumps({
            "status": "MEASURED", "expected_pairs": 4}))
        (self.reports / "fps_device_info.txt").write_text(
            "FPS_BENCHMARK_DEVICE: test\nFPS_BENCHMARK_CONTEXT: test\n")
        self.prepare()
        self.verify_fixture(extract=True)
        packaging = [sys.executable, str(tools / "package_cathedral_evidence.py")]
        archive = self.reports / "CATHEDRAL_SEND_TO_CHATGPT.zip"
        self.set_log(600)
        self.distribution.write_text(self.log.read_text())
        self.mark_fresh()
        result = subprocess.run(packaging, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("distribution=600, CSV=300, summary=300", result.stderr)
        self.assertFalse(archive.exists())
        self.set_log(300)
        self.verify_fixture(extract=True)
        self.mark_fresh()
        result = subprocess.run(packaging, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        with ZipFile(archive) as bundle:
            status = json.loads(bundle.read("performance/fps_report_status.json"))
            self.assertEqual(status["frames"], 300)
            self.assertIn("performance/fps_frame_distribution.txt", bundle.namelist())

    def test_under_100_and_duplicate_or_malformed_report(self):
        self.prepare(count=15)
        self.assertEqual(self.verify_fixture(extract=True), (5, 75))
        self.set_log(75, repeat=2)
        with self.assertRaisesRegex(ValueError, "exactly one"):
            self.verify_fixture(extract=True)
        self.set_log(75)
        self.log.write_text(self.log.read_text().replace("p95_ms=30.000000", "p95_ms=12.000000"))
        with self.assertRaisesRegex(ValueError, "invalid frame count or timing"):
            self.verify_fixture(extract=True)

    def test_stale_and_future_csv_are_rejected(self):
        self.prepare()
        self.mark_fresh()
        now = time.time()
        for stamp in (now - 181, now + 5):
            with self.subTest(stamp=stamp):
                os.utime(self.csv, (stamp, stamp))
                with self.assertRaisesRegex(ValueError, "missing or stale FPS CSV"):
                    validate(self.reports, extract=True, now=now)
