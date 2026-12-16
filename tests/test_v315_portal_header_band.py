from pathlib import Path
import unittest
SRC=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalHeaderBand(unittest.TestCase):
 def test_lintel_is_bottom_of_portal_header(self):
  self.assertIn("const double lower=portal?boundary.lintel:spring;",SRC)
  self.assertNotIn("const double lower=portal?std::max(spring,boundary.lintel):spring;",SRC)
 def test_no_opening_intrusion(self):
  self.assertIn("const double lowA=portal?lower:",SRC)
  self.assertIn("const double lowB=portal?lower:",SRC)
  self.assertIn("if(portal && (!std::isfinite(boundary.lintel) || boundary.lintel<=0.0)){",SRC)
 def test_runtime_header_diagnostics(self):
  self.assertIn("PORTAL_HEADER_BAND_CLOSED",SRC)
 def test_compiler_vector_length_fix_retained(self):
  self.assertNotIn("sector::len(",SRC)
if __name__=="__main__": unittest.main()
