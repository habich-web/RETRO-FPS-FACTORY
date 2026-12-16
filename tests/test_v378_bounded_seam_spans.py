import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class BoundedSeamSpans(unittest.TestCase):
 def test_max_span(self):
  self.assertIn('constexpr double maxPortalSpan=.75;',S)
  self.assertIn('spanSquared>maxPortalSpan*maxPortalSpan',S)
 def test_tighter_curve_sampling(self):
  self.assertIn('constexpr double maxProfileDeviation=.006;',S)
  self.assertIn('lowError>maxProfileDeviation || highError>maxProfileDeviation',S)
 def test_guarded_recursion(self):
  self.assertIn('if(depth<8 && spanSquared>1e-12 &&',S)
  self.assertIn('if(!std::isfinite(spanSquared))',S)
 def test_existing_door_clip(self):
  self.assertIn('const double cutBottom=std::max(seamLowerBound,',S)
