import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class QuarterClearance(unittest.TestCase):
 def test_quarter_roof_sampling(self):
  self.assertIn('const double lowQuarter0=lowerAt(quarter0);',S)
  self.assertIn('const double highQuarter1=upperAt(quarter1);',S)
 def test_clearance_crossing(self):
  self.assertIn('const bool quarterApertureCrossing=',S)
  self.assertIn('apertureCrossing || quarterApertureCrossing)){',S)
 def test_terminal_guard(self):
  self.assertIn('if(!valid0 || !validQuarter0 || !validMid ||',S)
  self.assertIn('!validQuarter1 || !valid1)',S)
 def test_invalid_sample_rejected(self):
  self.assertIn('!std::isfinite(highQuarter0)||!std::isfinite(highQuarter1)',S)
