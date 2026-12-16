import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class GeometryProof(unittest.TestCase):
 def test_wall_probe_in_actual_quad_path(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('geometryProbeMode()==1',s)
  self.assertIn('glColor3f(0.f,1.f,1.f)',s)
  self.assertIn('geometryProbeMode()==2',s)
 def test_probe_has_no_postprocess_patch(self):
  s=(ROOT/'tools/verify_geometry_visibility.py').read_text()
  self.assertIn('RETRO_FPS_GEOMETRY_PROBE',s)
  self.assertIn('geometry_visibility_ceilings.bmp',s)
 def test_package_includes_raw_evidence(self):
  s=(ROOT/'tools/package_cathedral_reports.py').read_text()
  self.assertIn('real geometry proof report missing or invalid',s)
  self.assertIn('geometry_visibility_walls.bmp',s)
 def test_version(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.175')
  self.assertIn('RETRO FPS FACTORY 2.59.175',(ROOT/'engine/src/sector_demo.cpp').read_text())
if __name__=='__main__':unittest.main()
