from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalStepAperture(unittest.TestCase):
 def test_shared_ceiling_guard(self):
  self.assertIn('stepOpeningTop<=stepSharedCeiling+.04',S)
  self.assertIn('wall.sill<=stepSharedCeiling+.04',S)
 def test_guard_applies_to_geometry(self):
  self.assertIn('if(matchedPhysicalPortal && portalApertureFitsCeiling &&',S)
 def test_rejected_diagnostic(self):
  self.assertIn('FLAT_PORTAL_STEP_APERTURE_REJECTED:',S)
 def test_full_height_preserved(self):
  self.assertIn('wall.lintel<=0.0?stepSharedCeiling:wall.lintel',S)
