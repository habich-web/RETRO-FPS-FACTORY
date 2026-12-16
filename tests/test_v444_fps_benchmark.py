from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
class Benchmark(unittest.TestCase):
 def test_real_sector_renderer(self):
  s=(R/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('RETRO_FPS_BENCHMARK',s)
  self.assertIn('retro_fps_sector_fps.csv',s)
  self.assertIn('SDL_GetPerformanceCounter()',s)
  self.assertIn('fpsCsv.flush()',s)
 def test_menu_and_launcher(self):
  m=(R/'START_HERE.bat').read_text()
  self.assertIn('if errorlevel 13 goto FPSBENCH',m)
  self.assertIn('choice /C 1234567890ABC',m)
  b=(R/'tools/commands/BENCHMARK_FPS.bat').read_text()
  self.assertIn('retro_fps_sector_demo.exe',b)
  self.assertIn('RETRO_FPS_BENCHMARK=1',b)
 def test_version(self):self.assertRegex((R/'VERSION').read_text().strip(),r'^2\.\d+\.\d+$')
