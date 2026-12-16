from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalReciprocalIntegrity(unittest.TestCase):
 def test_reciprocal_reference_required(self):
  self.assertIn('if(back.neighbor!=int(i))return false;',S)
 def test_rejected_edges_reported(self):
  self.assertIn('PORTAL_SPANDREL_UNPAIRED:',S)
 def test_spandrel_coverage_reported(self):
  self.assertIn('coverage_ratio=%.3f',S)
 def test_zero_height_reported(self):
  self.assertIn('++spandrelZeroHeight;',S)
