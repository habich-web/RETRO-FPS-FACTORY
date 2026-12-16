from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class FullHeightJointHeadroom(unittest.TestCase):
 def test_no_lintel_clamp_on_full_height_roof(self):
  self.assertIn("if(boundary.lintel<=0.0)\n      return std::pair<double,double>{std::min(ours,theirs)",S)
 def test_shared_joint_headroom_both_rooms(self):
  self.assertIn("std::max(r.floorAt(jointA),adjacent.floorAt(jointA))",S)
  self.assertIn("std::max(r.floorAt(jointB),adjacent.floorAt(jointB))",S)
  self.assertIn("jointLowA-floorA<2.35 || jointLowB-floorB<2.35",S)
 def test_other_portals_retained(self):
  self.assertIn("std::max(boundary.lintel,std::min(ours,theirs))",S)
 def test_no_missing_len_symbol(self):
  self.assertNotIn("sector::len(",S)
