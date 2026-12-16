from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class Audit(unittest.TestCase):
 def test_surface_submission_is_instrumented(self):
  self.assertIn('wallAudit().emit(a,b,lowA,lowB,hiA,hiB,mat);',S)
  self.assertIn('RETRO_FPS_WALL_AUDIT',S)
  self.assertIn('reports/sector_wall_surfaces.csv',S)
 def test_source_attribution(self):
  self.assertIn('"architectural_decoration"',S)
  self.assertIn('"sector_wall_or_portal"',S)
  self.assertIn('"door_header_or_frame"',S)
  self.assertIn('wall.neighbor,',S)
 def test_bounded_and_opt_in(self):
  self.assertIn('rows>=250000',S)
  self.assertIn('enabled=e&&std::string(e)=="1"',S)
  self.assertIn('suspect_tall',S)
if __name__=='__main__':unittest.main()
