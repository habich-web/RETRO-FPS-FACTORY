import unittest
from pathlib import Path
SRC=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalVisibleFascia(unittest.TestCase):
 def test_floor_relative_headroom(self):
  self.assertIn("const double floor0=std::max(r.floorAt(q0),adjoiningPortalRoom.floorAt(q0));",SRC)
  self.assertIn("const double clearance=2.35;",SRC)
 def test_underside_follows_roof(self):
  self.assertIn("v(q0,z0-fascia0)",SRC)
  self.assertIn("v(q1,z1-fascia1)",SRC)
 def test_finite_and_two_endpoint_guard(self):
  self.assertIn("std::isfinite(floor0)&&std::isfinite(floor1)",SRC)
  self.assertIn("fascia0>.02&&fascia1>.02",SRC)
 def test_no_invalid_vector_len(self):
  self.assertNotIn("sector::len(",SRC)
if __name__=="__main__":unittest.main()
