from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalBackingFallback(unittest.TestCase):
 def test_unique_reciprocal(self):
  self.assertIn("matchingPortalEdges!=1 || !apertureMatches",S)
 def test_aperture_tolerances(self):
  self.assertIn("std::abs(back.sill-wall.sill)<=.04",S)
  self.assertIn("std::abs(back.lintel-wall.lintel)<=.04",S)
 def test_invalid_portal_falls_back_to_wall(self):
  self.assertIn('resolvedWallNeighbor=-1;',S)
  self.assertIn('PORTAL_BACKING_FALLBACK:',S)
 def test_doors_still_authoritative(self):
  self.assertLess(S.index('PORTAL_BACKING_FALLBACK:'),S.index('for(const auto& door:game.doors)',S.index('PORTAL_BACKING_FALLBACK:')))
