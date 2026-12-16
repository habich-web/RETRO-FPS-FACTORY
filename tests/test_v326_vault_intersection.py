from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class VaultIntersection(unittest.TestCase):
 def test_uses_actual_roof_profile(self):
  self.assertIn("const auto [lo,hi]=roofLevels(point);",S)
  self.assertIn("const auto [cutLow,cutHigh]=roofLevels(cut);",S)
 def test_bounded_search(self):
  self.assertIn("iteration<20",S)
  self.assertIn("if(hi-lo>jointMinHeight)inside=t;",S)
 def test_no_linear_cut_height(self):
  self.assertNotIn("const double cutHigh=topStart+(topFinish-topStart)*t;",S)
 def test_retain_headroom(self):
  self.assertIn("jointLowA-floorA<2.35 || jointLowB-floorB<2.35",S)
