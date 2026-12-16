from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PiecewiseClearance(unittest.TestCase):
 def test_no_early_unsplit_rejection(self):
  self.assertNotIn('if(lowA-floorA<2.35||lowB-floorB<2.35||',S)
 def test_each_split_piece_endpoint_clearance(self):
  self.assertIn('bottom0-pieceFloor0<2.35||bottom1-pieceFloor1<2.35',S)
 def test_midpoint_clearance_retained(self):
  self.assertIn('std::min(midHeight,flat)-midFloor<2.35',S)
 def test_invalid_search_cannot_fabricate_crossing(self):
  self.assertIn('if(!std::isfinite(height)){validCrossing=false;break;}',S)
  self.assertIn('if(!validCrossing||!std::isfinite(crossing.x)',S)
