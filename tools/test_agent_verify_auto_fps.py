import csv
import importlib.util
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location('verify_auto_fps', Path(__file__).with_name('verify_auto_fps.py'))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

class BenchmarkTests(unittest.TestCase):
    def run_rows(self, rows):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'fps.csv'
            with path.open('w', newline='') as stream:
                writer = csv.writer(stream)
                writer.writerow(['elapsed_s','frames','average_fps','average_render_submit_ms','average_swap_wait_ms'])
                writer.writerows(rows)
            return module.verify(path, now=path.stat().st_mtime)

    def test_elapsed_weighting(self):
        rows = [[5, 50, 10, 1, 0]]*4 + [[10, 1000, 100, 1, 0]]
        self.assertEqual(self.run_rows(rows), (5, 1200, 40.0))

    def test_invalid_samples(self):
        for bad in ([5, 50, 'nan', 1, 0], [0, 50, 10, 1, 0],
                    [5, 50, 10, -1, 0], [5, 0, 10, 1, 0],
                    [5, 50, 10, 1]):
            with self.subTest(bad=bad):
                with self.assertRaises((ValueError, TypeError)):
                    self.run_rows([[5, 50, 10, 1, 0]]*5 + [bad])


    def test_benchmark_exports_per_frame_distribution_and_packages_fresh_evidence(self):
        root = Path(__file__).resolve().parents[1]
        source = (root / "engine/src/sector_demo.cpp").read_text(encoding="utf-8")
        batch = (root / "tools/commands/AUTO_BENCHMARK_FPS.bat").read_text(encoding="utf-8")
        package = (root / "tools/package_cathedral_evidence.py").read_text(encoding="utf-8")
        self.assertIn("class BenchmarkFrameTimes", source)
        self.assertEqual(source.count("benchmarkTimes.add(frameMs);"), 1)
        self.assertIn("benchmarkTimes.report(stderr);", source)
        self.assertIn("FPS_FRAME_DISTRIBUTION:", source)
        self.assertIn("fps_frame_distribution.txt", batch)
        helper = (root / "tools/verify_fps_evidence.py").read_text(encoding="utf-8")
        self.assertIn("FPS_FRAME_DISTRIBUTION:", helper)
        self.assertLess(batch.index("verify_fps_evidence.py"), batch.index("Fresh benchmark evidence is ready"))
        self.assertIn("validate(reports", package)
        self.assertIn("fps_frame_distribution.txt", package)
        self.assertIn("performance/fps_frame_distribution.txt", package)
