import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalEnvelopeAudit(unittest.TestCase):
 def test_skip_reason(self):
  self.assertIn('PORTAL_SPANDREL_ENVELOPE_SKIP:',S)
  self.assertIn('"nonfinite":"no_upper_masonry"',S)
 def test_reciprocal_classification(self):
  self.assertIn('reciprocalFullHeight=reciprocalLintelFound &&',S)
  self.assertIn('wall.lintel<=0.0 && reciprocalLintel<=0.0;',S)
 def test_asymmetric_lintel(self):
  self.assertIn('PORTAL_ENVELOPE_ASYMMETRY:',S)
 def test_diagnostic_not_geometry_change(self):
  self.assertIn('const double portalTop=reciprocalFullHeight?portalSharedCeiling:',S)
