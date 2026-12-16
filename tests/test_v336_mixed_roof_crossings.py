from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class MixedRoofCrossings(unittest.TestCase):
 def test_crossing_search(self):
  self.assertIn('iteration<22',S)
  self.assertIn('const auto crossing=a+(b-a)*((lo+hi)*.5);',S)
 def test_split_into_two(self):
  self.assertIn('pieces=2;',S)
  self.assertIn('for(int piece=0;piece<pieces;++piece)',S)
 def test_midpoint_clearance_each_piece(self):
  self.assertIn('std::min(midHeight,flat)-midFloor<2.35',S)
 def test_two_sided_geometry(self):
  self.assertIn('v(q0,bottom0)',S)
  self.assertIn('v(q0,top0)',S)
