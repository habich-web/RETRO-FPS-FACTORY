import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
from types import SimpleNamespace
from fixed_vbo_sweep import telemetry, summarize, FRAMES

LINE = "WALL_VBO_MEASURED: batches=20 hits=15 uploaded_bytes=512 buffers=2 fallbacks=0"

class VboSweepTests(unittest.TestCase):
    def test_requires_measured_gpu_activity(self):
        for log in ("", "WALL_VBO_TOTAL_INCLUDING_WARMUP: batches=20", LINE+"\n"+LINE,
                    LINE.replace("hits=15", "hits=0"), LINE.replace("buffers=2", "buffers=8193")):
            with self.subTest(log=log), self.assertRaises(ValueError):
                telemetry(log, True)
        with self.assertRaises(ValueError):
            telemetry(LINE, False)
        self.assertEqual(telemetry(LINE, True)["hits"], 15)

    def test_gpu_counter_bounds(self):
        for log in (LINE.replace("hits=15", "hits=21"),
                    LINE.replace("uploaded_bytes=512", "uploaded_bytes=67108865"),
                    LINE.replace("buffers=2", "buffers=0"),
                    LINE.replace("fallbacks=0", "fallbacks=-1")):
            with self.subTest(log=log), self.assertRaises(ValueError):
                telemetry(log, True)
        self.assertEqual(telemetry(LINE.replace("uploaded_bytes=512", "uploaded_bytes=67108864"), True)["uploaded_bytes"], 67108864)
        with self.assertRaises(ValueError):
            telemetry("WALL_VBO_TOTAL_INCLUDING_WARMUP: batches=20", False)

    def test_changed_executable_aborts_before_next_rotation(self):
        from fixed_vbo_sweep import main
        with TemporaryDirectory() as directory:
            exe = Path(directory) / "game.exe"
            exe.write_bytes(b"original")
            def run(*args, **kwargs):
                exe.write_bytes(b"changed")
                return SimpleNamespace(stdout=b"diagnostic", stderr=b"", check_returncode=lambda: None)
            with patch("sys.argv", ["sweep", str(exe), str(Path(directory) / "report")]), patch("fixed_vbo_sweep.subprocess.run", side_effect=run) as mocked:
                with self.assertRaisesRegex(ValueError, "Executable changed"):
                    main()
                self.assertEqual(mocked.call_count, 1)
                self.assertEqual((Path(directory) / "report" / "0-cpu.stdout.log").read_bytes(), b"diagnostic")
                self.assertFalse((Path(directory) / "report" / "fixed_vbo_sweep.json").exists())

    def test_matched_comparison_never_promotes(self):
        key = ("device", "context", [4]*FRAMES)
        runs = [(key, [20.0]*FRAMES), (key, [10.0]*FRAMES)] * 2
        runs[2], runs[3] = runs[3], runs[2]
        counters = [None, telemetry(LINE, True), telemetry(LINE, True), None]
        report = summarize(runs, counters, "a"*64)
        self.assertEqual(report["frame_time_change_percent"], -50.0)
        self.assertFalse(report["software_renderer_detected"])
        for renderer in ("llvmpipe (LLVM)", "GDI Generic", "Google SwiftShader", "softpipe"):
            software_runs = [((renderer, key[1], key[2]), times) for _, times in runs]
            self.assertTrue(summarize(software_runs, counters, "a"*64)["software_renderer_detected"])
        self.assertFalse(report["promotion_authorized"])
        self.assertFalse(report["visual_equivalence_verified"])
        with self.assertRaises(ValueError):
            summarize(runs, [None]*4, "a"*64)

    def test_gpu_fallback_share_preserves_rotation_identity(self):
        key = ("device", "context", [4]*FRAMES)
        runs = [(key, [12.0]*FRAMES)]*4
        mixed = telemetry(LINE.replace("fallbacks=0", "fallbacks=5"), True)
        clean = telemetry(LINE, True)
        report = summarize(runs, [None, mixed, clean, None], "a"*64)
        self.assertEqual(report["gpu_fallback_percent"], [None, 20.0, 0.0, None])
        self.assertFalse(report["promotion_authorized"])
        self.assertEqual(report["status"], "NOT_VERIFIED")

    def test_tail_latency_exposes_slow_frames(self):
        key = ("device", "context", [4]*FRAMES)
        times = [10.0]*(FRAMES-1)+[200.0]
        counters = [None, telemetry(LINE, True), telemetry(LINE, True), None]
        report = summarize([(key, times)]*4, counters, "a"*64)
        self.assertEqual(report["max_frame_ms"], [200.0]*4)
        for percentile in (95, 99):
            expected = sorted(times)[(percentile*FRAMES+99)//100-1]
            self.assertEqual(report[f"p{percentile}_frame_ms"], [expected]*4)
