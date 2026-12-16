"""Migrated v2.74 contract: wall-local cathedral ownership supersedes room-wide override."""
import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class CathedralThresholdTests(unittest.TestCase):
 def test_threshold_material_is_wall_local(self):
  self.assertNotIn('cathedralThresholdRoom',S)
  self.assertIn('} portalMasonry(hasValidPortalNeighbor &&',S)
  self.assertIn('~PortalMasonryScope(){gothicMasonryRoom=previous;}',S)
 def test_cathedral_neighbor_is_indoor(self):
  self.assertIn('!w.rooms[resolvedWallNeighbor].outdoor',S)
