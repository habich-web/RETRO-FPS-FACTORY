import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class TerminalApertureSamples(unittest.TestCase):
 def test_reject_all_invalid_terminal_samples(self):
  self.assertIn('if(!valid0 || !validQuarter0 || !validMid ||',S)
 def test_no_old_partial_guard(self):
  self.assertNotIn('if(!validMid && valid0 && valid1)',S)
 def test_adaptive_split_kept(self):
  self.assertIn('apertureCrossing || quarterApertureCrossing)){' ,S)
  self.assertIn('self(self,a0,mid,low0,midLow,depth+1);',S)
 def test_protected_doorway_kept(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop);',S)
