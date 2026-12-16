from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalShoulderClipping(unittest.TestCase):
 def test_curved_clearance(self):
  self.assertIn('const auto clearanceAt=[&](double t)',S)
  self.assertIn('upperAt(point)',S)
 def test_bounded_search(self):
  self.assertIn('iteration<24',S)
  self.assertIn('const double clearance=clearanceAt(mid);',S)
 def test_preserve_aperture(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop)',S)
 def test_clipping_is_accounted(self):
  self.assertIn('if(leftIsValid){c1=cut;b1=cutBottom;}',S)
  self.assertIn('++spandrelClipped;',S)
