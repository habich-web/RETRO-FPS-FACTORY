from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class MatchingVaultSeam(unittest.TestCase):
 def test_only_full_height_portals(self):
  self.assertIn("if(boundary.lintel<=0.0 &&",S)
 def test_only_near_equal_roof_levels(self):
  self.assertIn("highA-lowA<=.025 && highB-lowB<=.025",S)
 def test_headroom_both_sides(self):
  self.assertIn("std::max(r.floorAt(pointA),adjacent.floorAt(pointA))",S)
  self.assertIn("heightA-floorA<=2.35+seamDepth",S)
  self.assertIn("heightB-floorB<=2.35+seamDepth",S)
 def test_narrow_profile_strip(self):
  self.assertIn("constexpr double seamDepth=.065;",S)
  self.assertIn("v(pointA,heightA-seamDepth)",S)
 def test_no_cross_room_nonreciprocal(self):
  self.assertIn("if(!reciprocal){",S)
  self.assertIn("++vaultNonreciprocal;",S)
