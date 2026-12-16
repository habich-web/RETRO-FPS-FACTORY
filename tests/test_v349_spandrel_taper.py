from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class SpandrelTaper(unittest.TestCase):
 def test_clips_local_height_not_constant_high(self):
  self.assertIn('const double clearance=clearanceAt(mid);',S)
  self.assertIn('const double fraction=(lo+hi)*.5;',S)
 def test_mixed_seams_not_discarded_entirely(self):
  self.assertNotIn('if((h0<=minHeight || h1<=minHeight) && mixedRoofOwnership)',S)
 def test_rechecks_cut_endpoints(self):
  self.assertIn('const double renderTop0=upperAt(c0);',S)
  self.assertIn('renderTop0-b0<minHeight-.002',S)
 def test_subdivides_top_curvature(self):
  self.assertIn('topCurveError>.012',S)
