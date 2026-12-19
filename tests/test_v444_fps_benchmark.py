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
 def test_unattended_benchmark_clears_diagnostic_overrides(self):
  b=(R/'tools/commands/AUTO_BENCHMARK_FPS.bat').read_text()
  for name in ('RETRO_FPS_GEOMETRY_PROBE',
               'RETRO_FPS_SURFACE_OWNER_PROBE',
               'RETRO_FPS_ARCH_TRACE',
               'RETRO_FPS_PORTAL_AUDIT',
               'RETRO_FPS_PORTAL_STEP_AUDIT',
               'RETRO_FPS_PRIMITIVE_AUDIT',
               'RETRO_FPS_WALL_AUDIT',
               'RETRO_FPS_NEUTRAL_WALL_PROBE',
               'RETRO_FPS_WALL_MATERIAL_PROBE',
               'RETRO_FPS_LEGACY_CATHEDRAL_ORDINARY_WALLS',
               'RETRO_FPS_FLAT_WALL_PROBE',
               'RETRO_FPS_VAULT_ROOM',
               'RETRO_FPS_ISOLATE_PASS',
               'RETRO_FPS_CAPTURE_ARCH_MODE',
               'RETRO_FPS_CEILING_ROOM',
               'RETRO_FPS_WALL_ROOM',
               'RETRO_FPS_WALL_INDEX',
               'RETRO_FPS_WALL_LEDGER',
               'RETRO_FPS_ISOLATE_ARCHITECTURE',
               'RETRO_FPS_ORNAMENT_ROOM',
               'RETRO_FPS_HIDE_ASSEMBLIES',
               'RETRO_FPS_VISUAL_PROBE',
               'RETRO_FPS_DEPTH_OCCUPANCY_PROBE',
               'RETRO_FPS_ROOF_RAY_PROBE'):
   self.assertIn(f'set "{name}="',b)
  self.assertIn('RETRO_FPS_BENCHMARK=1',b)
 def test_auto_benchmark_captures_gpu_and_display_context(self):
  b=(R/'tools/commands/AUTO_BENCHMARK_FPS.bat').read_text()
  self.assertIn('FPS_BENCHMARK_DEVICE:',b)
  self.assertIn('FPS_BENCHMARK_CONTEXT:',b)
  self.assertIn('fps_device_info.txt',b)
  package=(R/'tools/package_cathedral_evidence.py').read_text()
  self.assertIn("performance/fps_device_info.txt",package)
  self.assertIn("performance/fps_summary.json",package)
  self.assertIn("abs(device.stat().st_mtime-fps.stat().st_mtime)>180",package)
  self.assertIn("abs(summary.stat().st_mtime-fps.stat().st_mtime)>180",package)
  self.assertIn("json.loads(summary.read_text",package)
 def test_version(self):self.assertRegex((R/'VERSION').read_text().strip(),r'^2\.\d+\.\d+$')
