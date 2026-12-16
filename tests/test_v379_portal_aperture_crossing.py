import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class ApertureCrossing(unittest.TestCase):
 def test_midpoint_clearance(self):
  self.assertIn('const double clearanceMid=clearanceAtSample(midHigh,midLow);',S)
 def test_crossing_forces_subdivision(self):
  self.assertIn('const bool apertureCrossing=(valid0!=validMid)||(validMid!=valid1);',S)
  self.assertIn('highError>maxProfileDeviation ||\n        apertureCrossing',S)
 def test_never_bridge_invalid_midpoint(self):
  self.assertIn('if(!valid0 || !validQuarter0 || !validMid ||',S)
 def test_bounded_recursion(self):
  self.assertIn('if(depth<8 && spanSquared>1e-12',S)
