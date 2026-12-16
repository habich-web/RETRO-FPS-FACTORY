import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalShoulderGuard(unittest.TestCase):
 def test_no_inverted_clamp(self):
  self.assertNotIn('std::clamp(zLeft,seamLowerBound,topLeft)',S)
  self.assertNotIn('std::clamp(zRight,seamLowerBound,topRight)',S)
 def test_submerged_endpoint_collapses(self):
  self.assertIn('std::min(topLeft,std::max(lowerAt(q0),seamLowerBound))',S)
  self.assertIn('std::min(topRight,std::max(lowerAt(q1),seamLowerBound))',S)
 def test_clip_never_below_opening(self):
  self.assertIn('std::max(seamLowerBound,lowerAt(point))',S)
  self.assertIn('const double cutBottom=std::max(seamLowerBound,',S)
 def test_curve_bisection_retained(self):
  self.assertIn('iteration<24',S)
  self.assertIn('const double top=upperAt(point)',S)
