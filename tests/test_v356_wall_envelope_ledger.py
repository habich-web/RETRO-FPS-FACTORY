from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class WallEnvelopeLedger(unittest.TestCase):
 def test_csv_fields(self):
  self.assertIn('edge_length,sill,lintel',S)
  self.assertIn('neighbor_floor,neighbor_ceil,oversize_candidate',S)
 def test_large_surface_diagnostics(self):
  self.assertIn('OVERSIZE_WALL_ENVELOPE:',S)
  self.assertIn('auditEdgeLength>12.0',S)
 def test_portal_classification(self):
  self.assertIn('hasValidPortalNeighbor?1:0',S)
