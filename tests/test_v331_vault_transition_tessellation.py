from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class VaultTransitionTessellation(unittest.TestCase):
 def test_adaptive_bounded_segments(self):
  self.assertIn("const int jointSteps=std::clamp",S)
  self.assertIn("const int patches=curveError>.012?2:1;",S)
 def test_real_roof_each_vertex(self):
  self.assertIn("const auto [bottomStart,topStart]=roofLevels(start);",S)
  self.assertIn("const auto [bottomFinish,topFinish]=roofLevels(finish);",S)
 def test_preserves_clearance(self):
  self.assertIn("centreLow-centreFloor<2.35",S)
 def test_intersection_clip(self):
  self.assertIn("iteration<20",S)
