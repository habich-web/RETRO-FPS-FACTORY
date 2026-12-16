import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class CurvedPortalClipper(unittest.TestCase):
 def test_one_shared_lower_profile(self):
  self.assertEqual(S.count('const auto lowerAt=[&](sector::V point)'),1)
  self.assertLess(S.index('const auto lowerAt=[&](sector::V point)'),S.index('const auto emitSeam=[&]'))
 def test_clip_bisection_uses_curve(self):
  self.assertIn('const double bottom=std::max(seamLowerBound,lowerAt(point));',S)
  self.assertNotIn('left+(right-left)*t',S)
 def test_final_cut_uses_curve(self):
  self.assertIn('const double cutBottom=std::max(seamLowerBound,lowerAt(cut));',S)
  self.assertIn('if(!std::isfinite(cutBottom))',S)
 def test_endpoint_sampling(self):
  self.assertIn('std::max(lowerAt(q0),seamLowerBound)',S)
  self.assertIn('std::max(lowerAt(q1),seamLowerBound)',S)
