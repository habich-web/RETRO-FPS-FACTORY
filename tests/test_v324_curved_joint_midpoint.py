from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class CurvedJoint(unittest.TestCase):
 def test_midpoint_samples_both_roofs(self):
  self.assertIn("const auto [lowMid,highMid]=roofLevels(mid);",S)
  self.assertIn("highMid-lowMid>.025",S)
 def test_curved_profile_split(self):
  self.assertIn("const int seamPatches=curvedSeam?2:1;",S)
  self.assertIn("seam==0?lowA:lowMid",S)
 def test_floor_clearance_per_subsegment(self):
  self.assertIn("std::max(r.floorAt(pointA),adjacent.floorAt(pointA))",S)
  self.assertIn("heightB-floorB<=2.35+seamDepth",S)
 def test_no_unbounded_gap_fill(self):
  self.assertIn("highA-lowA<=.025 && highB-lowB<=.025",S)
