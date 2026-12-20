import tempfile
import unittest
from pathlib import Path
from fixed_cache_sweep import FRAMES, compare, parse


class FixedSweepTests(unittest.TestCase):
    def run_sample(self, cached=False, ms=10, count=42, batches=5):
        log = ("FPS_BENCHMARK_DEVICE: test\n"
               "FPS_BENCHMARK_CONTEXT: mode=fixed-regression seed=18484 drawable=800x600 "
               "size_known=1 swap_known=1 swap_interval=0\n")
        if cached:
            log += f"CACHED_WALL_ARRAY_SWEEP: batches={batches}\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "run.csv"
            path.write_text("seed,frame,width,height,frame_ms,architectural_primitives\n"
                            + "".join(f"18484,{i},800,600,{ms},{count}\n"
                                      for i in range(FRAMES)), encoding="utf-8")
            return parse(path, log, cached)

    def test_abba(self):
        off = self.run_sample()
        on = self.run_sample(True, 8)
        self.assertEqual(compare([off, on, on, off])["frame_time_change_percent"], -20)

    def test_geometry_changed(self):
        off = self.run_sample()
        on = self.run_sample(True, count=41)
        with self.assertRaisesRegex(ValueError, "geometry mismatch"):
            compare([off, on, on, off])

    def test_no_cache_work(self):
        with self.assertRaisesRegex(ValueError, "No cached batches"):
            self.run_sample(True, batches=0)

    def test_invalid_time(self):
        with self.assertRaisesRegex(ValueError, "Invalid frame"):
            self.run_sample(ms="nan")

    def test_compare_rejects_invalid_series(self):
        key, valid = self.run_sample()
        for invalid in (valid[:-1], [0.0] * FRAMES, [float('nan')] * FRAMES,
                        [float('inf')] * FRAMES, [-1.0] * FRAMES):
            with self.subTest(length=len(invalid), first=invalid[0]):
                with self.assertRaisesRegex(ValueError, 'Invalid timing series'):
                    compare([(key, valid)] * 3 + [(key, invalid)])

    def test_compare_rejects_overflow(self):
        key, _ = self.run_sample()
        with self.assertRaisesRegex(ValueError, 'Timing total overflow'):
            compare([(key, [1e308] * FRAMES)] * 4)

    def test_compare_rejects_nonfinite_percentage(self):
        key, _ = self.run_sample()
        off = (key, [1e-200] * FRAMES)
        on = (key, [1e200] * FRAMES)
        with self.assertRaisesRegex(ValueError, 'Nonfinite timing change'):
            compare([off, on, on, off])
