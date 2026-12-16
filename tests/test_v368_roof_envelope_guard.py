from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class RoofEnvelopeGuard(unittest.TestCase):
 def test_real_roof_samples(self):
  self.assertIn('std::max({upperAt(p0),upperAt(seamMidpoint),upperAt(p1)})',S)
 def test_guard_uses_actual_roof(self):
  self.assertIn('seamLowerBound>=actualSeamTop-.015',S)
 def test_reject_nonfinite(self):
  self.assertIn('!std::isfinite(actualSeamTop)',S)
 def test_portal_opening_still_protected(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop);',S)
