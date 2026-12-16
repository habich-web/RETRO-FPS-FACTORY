import unittest, tempfile, csv, importlib.util
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Tests(unittest.TestCase):
 def test_noninteractive_capture_and_trace(self):
  s=(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text()
  self.assertIn('--seed 18484 --capture',s)
  self.assertIn('RETRO_FPS_WALL_AUDIT=1',s)
  self.assertNotIn('"retro_fps_sector_demo.exe" --seed 18484\n',s)
  self.assertIn('if not exist "reports\\cathedral_first_frame_seed18484.bmp"',s)
  self.assertIn('if not exist "dist\\RetroFPS\\reports\\sector_wall_surfaces.csv"',s)
 def test_empty_capture_is_not_success(self):
  spec=importlib.util.spec_from_file_location('audit',ROOT/'tools/analyze_wall_surfaces.py')
  m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/'empty.csv';p.write_text('room,wall,neighbor,role,ax,ay,bx,by,low_a,low_b,high_a,high_b,material,width,max_height\n')
   with self.assertRaisesRegex(ValueError,'No valid renderer wall surfaces'):m.analyze(p)
 def test_gate_includes_test(self):
  self.assertIn('test_v25916_automatic_cathedral_capture.py',(ROOT/'tools/quality_gate.py').read_text())
if __name__=='__main__':unittest.main()
