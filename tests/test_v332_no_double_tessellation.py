from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class NoDoubleTessellation(unittest.TestCase):
 def test_outer_sampling_bounded(self):
  self.assertIn('std::min(edgeLength,12.0)*8.0)),16,96)',S)
 def test_local_curvature_only(self):
  self.assertIn('const int patches=curveError>.012?2:1;',S)
 def test_no_whole_edge_resubdivision(self):
  self.assertNotIn('std::ceil(edgeLength*2.0+curveError*12.0)',S)
 def test_headroom_still_checked(self):
  self.assertIn('centreLow-centreFloor<2.35',S)
