"""Regression tests for the fixed-seed wall-cache A/B benchmark."""
import csv
import tempfile
import unittest
from pathlib import Path

from compare_fps_wall_cache import compare


class WallCacheComparisonTests(unittest.TestCase):
    def write_csv(self, path, fps, submit):
        fields = ["elapsed_s", "frames", "average_fps",
                  "average_render_submit_ms", "average_swap_wait_ms"]
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.DictWriter(stream, fieldnames=fields)
            writer.writeheader()
            for _ in range(6):
                writer.writerow({
                    "elapsed_s": 5, "frames": fps * 5, "average_fps": fps,
                    "average_render_submit_ms": submit,
                    "average_swap_wait_ms": 0.4,
                })

    def write_log(self, path, cache):
        path.write_text(
            "FPS_BENCHMARK_DEVICE: vendor=Example | renderer=Test GPU | gl_version=4.6\n"
            "FPS_BENCHMARK_CONTEXT: mode=interactive seed=18484 drawable=1920x1080 swap_interval=1\n"
            f"FPS_BENCHMARK_WALL_CACHE: {cache}\n",
            encoding="utf-8",
        )

    def test_comparison_requires_matching_device_and_context(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            baseline = root / "baseline.csv"
            cached = root / "cached.csv"
            baseline_log = root / "baseline.log"
            cached_log = root / "cached.log"
            self.write_csv(baseline, 20, 40)
            self.write_csv(cached, 25, 30)
            self.write_log(baseline_log, "disabled")
            self.write_log(cached_log, "enabled")
            result = compare(baseline, cached, baseline_log, cached_log)
            self.assertEqual(result["baseline"]["weighted_average_fps"], 20)
            self.assertEqual(result["cached"]["weighted_average_fps"], 25)
            self.assertEqual(result["change_percent"]["weighted_average_fps"], 25.0)
            self.assertEqual(result["change_percent"]["average_render_submit_ms"], -25.0)

    def test_rejects_mismatched_device_context(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            baseline = root / "baseline.csv"
            cached = root / "cached.csv"
            baseline_log = root / "baseline.log"
            cached_log = root / "cached.log"
            self.write_csv(baseline, 20, 40)
            self.write_csv(cached, 20, 40)
            self.write_log(baseline_log, "disabled")
            self.write_log(cached_log, "enabled")
            cached_log.write_text(
                cached_log.read_text(encoding="utf-8").replace("1920x1080", "1280x720"),
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ValueError, "not comparable"):
                compare(baseline, cached, baseline_log, cached_log)

    def test_rejects_wrong_cache_mode(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            baseline = root / "baseline.csv"
            cached = root / "cached.csv"
            baseline_log = root / "baseline.log"
            cached_log = root / "cached.log"
            self.write_csv(baseline, 20, 40)
            self.write_csv(cached, 20, 40)
            self.write_log(baseline_log, "disabled")
            self.write_log(cached_log, "disabled")
            with self.assertRaisesRegex(ValueError, "wrong wall-cache mode"):
                compare(baseline, cached, baseline_log, cached_log)


if __name__ == "__main__":
    unittest.main()
