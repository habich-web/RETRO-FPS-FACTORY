import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class FlatPortalLogging(unittest.TestCase):
 def test_height_recorded(self):
  self.assertIn('const double infillHeight=upperCeiling-masonryBottom;',S)
  self.assertIn('std::isfinite(infillHeight) && infillHeight>.025',S)
 def test_newline_not_literal_backslash(self):
  self.assertIn('height=%.3f\\n",',S)
  self.assertNotIn('height=%.3f\\\\n",',S)
 def test_infill_guarded(self):
  self.assertIn('if(reciprocal && matchingPortalEnvelope &&',S)
 def test_shared_aperture(self):
  self.assertIn('const double lowerCeiling=std::min(r.ceil,other.ceil);',S)
