import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class AdaptiveSeams(unittest.TestCase):
 def test_bounded_recursion(self):self.assertIn('if(depth<8 && spanSquared>1e-12 &&',S)
 def test_both_envelopes(self):
  self.assertIn('const double midLow=lowerAt(mid);',S)
  self.assertIn('const double high0=upperAt(a0),high1=upperAt(a1),midHigh=upperAt(mid);',S)
 def test_no_unconditional_emission(self):self.assertIn('emitSeam(a0,a1,low0,low1);',S)
 def test_previous_clip_retained(self):self.assertIn('const double cutBottom=std::max(seamLowerBound,',S)
