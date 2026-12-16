from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class UpperWallMidpoint(unittest.TestCase):
 def test_midpoint_clearance(self):
  self.assertIn('const auto centre=(jointA+jointB)*.5;',S)
  self.assertIn('centreLow-centreFloor<2.35',S)
 def test_both_rooms_floor(self):
  self.assertIn('std::max(r.floorAt(centre),adjacent.floorAt(centre))',S)
 def test_upper_wall_counter(self):
  self.assertIn('upper_wall_patches=%u',S)
  self.assertIn('++vaultUpperWallPatches;',S)
 def test_log_ends_with_real_newline(self):
  self.assertIn('classification=%s\\n",',S)
  self.assertNotIn('classification=%s\\\\n",',S)
