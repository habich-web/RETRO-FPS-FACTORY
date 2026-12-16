import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PartialShoulderRefinement(unittest.TestCase):
 def test_partial_segment_refines(self):
  self.assertIn('if(depth<11 && spanSquared>1e-12 &&',S)
  self.assertIn('(valid0 || validQuarter0 || validMid ||',S)
 def test_both_halves_refined(self):
  self.assertIn('self(self,a0,mid,low0,midLow,depth+1);',S)
  self.assertIn('self(self,mid,a1,midLow,low1,depth+1);',S)
 def test_fully_valid_still_emitted(self):
  self.assertIn('emitSeam(a0,a1,low0,low1);',S)
 def test_bound_preserved(self):
  self.assertIn('if(depth<8 && spanSquared>1e-12',S)
