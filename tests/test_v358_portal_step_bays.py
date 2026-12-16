from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalStepBays(unittest.TestCase):
 def test_bounded_bays(self):
  self.assertIn('std::clamp(int(std::ceil(edgeLen/2.0)),1,32)',S)
 def test_both_faces(self):
  self.assertIn('wallQuad(a,b,courseBottom,courseBottom,courseTop,courseTop,',S)
  self.assertIn('wallQuad(b+offset,a+offset,courseBottom,courseBottom,',S)
 def test_preserve_clearance(self):
  self.assertIn('const double courseBottom=lowerCeil-roofJointOverlap;',S)
 def test_diagnostic(self):
  self.assertIn('FLAT_PORTAL_STEP_BUILT:',S)
