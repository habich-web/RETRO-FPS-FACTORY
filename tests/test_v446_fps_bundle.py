from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
S=(ROOT/'tools/package_cathedral_evidence.py').read_text()
class FpsBundle(unittest.TestCase):
 def test_fps_in_archive(self):
  self.assertIn("z.write(fps,'performance/retro_fps_sector_fps.csv')",S)
  self.assertIn("performance/fps_report_status.json",S)
 def test_no_fake_benchmark(self):
  self.assertIn("NOT_AVAILABLE",S)
  self.assertIn("FPS measurement may predate",S)
 def test_version(self):self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.446.0')
