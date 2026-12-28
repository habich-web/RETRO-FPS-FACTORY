import tempfile
import unittest
from pathlib import Path

from compare_fps_wall_cache import read_csv


class WallCacheTimingTests(unittest.TestCase):
    def sample(self, frames=100):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "sample.csv"
            path.write_text(
                "elapsed_s,frames,average_fps,average_render_submit_ms,average_swap_wait_ms\n"
                + "5,25,5,160,40\n" * 4
                + f"5,{frames},20,40,10\n", encoding="utf-8")
            return read_csv(path)

    def test_equal_frame_counts_have_equal_weight(self):
        result = self.sample()
        self.assertEqual(result["frames"], 200)
        self.assertEqual(result["weighted_average_fps"], 8)
        self.assertEqual(result["average_render_submit_ms"], 100)
        self.assertEqual(result["average_swap_wait_ms"], 25)

    def test_fractional_frames_are_not_truncated(self):
        with self.assertRaisesRegex(ValueError, "fractional frame count"):
            self.sample(100.5)

    def test_launcher_removes_raw_csv_before_both_captures(self):
        launcher = Path(__file__).parent / "commands" / "COMPARE_FPS_WALL_CACHE.bat"
        lines = launcher.read_text(encoding="utf-8").splitlines()
        captures = [i for i, line in enumerate(lines)
                    if '--seed 18484 --benchmark-seconds 30' in line]
        self.assertEqual(len(captures), 2)
        for i in captures:
            self.assertEqual(lines[i-2],
                             'if exist "retro_fps_sector_fps.csv" del /q "retro_fps_sector_fps.csv"')
            self.assertIn('if exist "retro_fps_sector_fps.csv" (popd & echo ERROR:', lines[i-1])
            self.assertIn('exit /b 1)', lines[i-1])
            self.assertIn('if not exist "retro_fps_sector_fps.csv"', lines[i+2])
