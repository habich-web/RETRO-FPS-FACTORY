from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalActualFix(unittest.TestCase):
 def test_nonpositive_lintels_match(self):
  self.assertIn('(back.lintel<=0.0 && wall.lintel<=0.0)',S)
 def test_positive_lintels_match_by_height(self):
  self.assertIn('(back.lintel>0.0 && wall.lintel>0.0 &&',S)
 def test_aperture_match_not_overwritten(self):
  self.assertIn('apertureMatches=apertureMatches||candidateApertureMatches;',S)
 def test_reject_ambiguous(self):
  self.assertIn('matchingPortalEdges!=1 || !apertureMatches',S)
