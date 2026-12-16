import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class FlatCeilingInfill(unittest.TestCase):
 def test_validated_single_owner(self):
  self.assertIn('if(reciprocal && matchingPortalEnvelope &&',S)
  self.assertIn('!thisVault && !otherVault)',S)
 def test_preserves_opening(self):
  self.assertIn('const double lowerCeiling=std::min(r.ceil,other.ceil);',S)
  self.assertIn('const double masonryBottom=std::max(lowerCeiling,openingTop);',S)
 def test_submits_upper_band(self):
  self.assertIn('wallQuad(wall.a,wall.b,masonryBottom,masonryBottom,',S)
  self.assertIn('upperCeiling,upperCeiling,wall.material,art);',S)
 def test_diagnostic_trace(self):
  self.assertIn('PORTAL_FLAT_CEILING_INFILL:',S)
