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
