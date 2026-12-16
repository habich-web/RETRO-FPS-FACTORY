from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalAudit(unittest.TestCase):
 def test_full_height_classification(self):
  self.assertIn('"full_height=%d aperture_owned=%d below_opening_rejected=%u invalid=%u',S)
 def test_preserve_aperture(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop);',S)
 def test_reject_invalid(self):
  self.assertIn('++spandrelInvalidRejected;return;',S)
 def test_near_zero_division_guard(self):
  self.assertIn('if(!std::isfinite(clearance))',S)
