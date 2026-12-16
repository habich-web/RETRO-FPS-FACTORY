import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class SectorGeometryProbe(unittest.TestCase):
 def test_actual_capture_executable_instrumented(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('RETRO_FPS_GEOMETRY_PROBE',s)
  self.assertIn('GEOMETRY_PROBE_ACTIVE:',s)
  self.assertIn('GEOMETRY_PROBE_DRAW:',s)
 def test_wall_quad_and_architecture_are_instrumented(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('probeWallColor=true',s)
  self.assertIn('probeRoofColor=true;architecture(',s)
  self.assertIn('glColor3f(0.f,1.f,1.f)',s)
  self.assertIn('glColor3f(1.f,0.f,0.f)',s)
 def test_probe_script_checks_executable_evidence(self):
  s=(ROOT/'tools/verify_geometry_visibility.py').read_text()
  self.assertIn("'probe_active'",s)
  self.assertIn("'draw_evidence'",s)
 def test_release_version(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.175')
if __name__=='__main__':unittest.main()
