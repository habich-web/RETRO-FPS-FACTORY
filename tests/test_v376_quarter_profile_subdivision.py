import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class QuarterProfileSubdivision(unittest.TestCase):
 def test_quarter_points(self):
  self.assertIn('const sector::V quarterLeft=p0+(pm-p0)*.5;',S)
  self.assertIn('const sector::V quarterRight=pm+(p1-pm)*.5;',S)
 def test_both_roof_profiles(self):
  self.assertIn('const double zQuarterLeft=lowerAt(quarterLeft);',S)
  self.assertIn('const double topQuarterRight=upperAt(quarterRight);',S)
 def test_independent_halves(self):
  self.assertIn('if(splitLeft){emitAdaptive(emitAdaptive,p0,quarterLeft,z0,zQuarterLeft,0);',S)
  self.assertIn('if(splitRight){emitAdaptive(emitAdaptive,pm,quarterRight,zm,zQuarterRight,0);',S)
 def test_nonfinite_guard(self):
  self.assertIn('if(!validSamples){++spandrelInvalidRejected;continue;}',S)
