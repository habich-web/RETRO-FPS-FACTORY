from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class TestSpandrelEnvelopeIntegrity(unittest.TestCase):
 def test_unique_reciprocal(self):
  self.assertIn('const bool reciprocal=reciprocalCount==1;',S)
  self.assertIn('PORTAL_SPANDREL_AMBIGUOUS:',S)
 def test_sill_and_lintel_match(self):
  self.assertIn('std::abs(wall.sill-reciprocalIt->sill)<=.04',S)
  self.assertIn('std::abs(wall.lintel-reciprocalIt->lintel)<=.04',S)
 def test_guard_before_masonry(self):
  self.assertIn('sectorArchitectureDiagnostic!=2 && matchingPortalEnvelope && !r.outdoor',S)
 def test_diagnostics(self):
  self.assertIn('PORTAL_SPANDREL_ENVELOPE_MISMATCH:',S)
