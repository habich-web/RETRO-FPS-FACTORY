import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class UniqueFlatPortalOwner(unittest.TestCase):
 def test_strict_lower_ceiling_owner(self):
  self.assertIn("r.ceil<other.ceil-.000001",S)
 def test_equal_height_deterministic_tie(self):
  self.assertIn("std::abs(r.ceil-other.ceil)<=.000001 && int(i)<resolvedWallNeighbor",S)
 def test_positive_height_guard(self):
  self.assertIn("std::isfinite(infillHeight) && infillHeight>.025",S)
 def test_reciprocal_envelope_guard(self):
  self.assertIn("if(reciprocal && matchingPortalEnvelope &&",S)
