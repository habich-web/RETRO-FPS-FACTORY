from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class CrossingOwnership(unittest.TestCase):
 def test_rib_endpoints_stay_out_of_center(self):
  self.assertIn('const double reach0=.34+2.31*(1.0-t0);',S)
  self.assertIn('const double reach1=.34+2.31*(1.0-t1);',S)
  self.assertNotIn('const double reach1=2.65*(1.0-t1);',S)
 def test_lantern_supports(self):
  self.assertIn('const double half=.22-.036*tier;',S)
  self.assertIn('if(tier<3)',S)
  self.assertIn('stoneBox(x-.019,low+.020,z-.019,x+.019,low+.054,z+.019);',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.409.0')
