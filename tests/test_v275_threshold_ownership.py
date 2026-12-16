"""Migrated v2.75 contract: reciprocal door ownership supersedes room-wide threshold."""
import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class ThresholdOwnershipTests(unittest.TestCase):
 def test_threshold_room_override_retired(self):
  self.assertNotIn('cathedralThresholdRoom',S)
 def test_door_wall_bounds(self):
  self.assertIn('remote<0 || static_cast<size_t>(remote)>=w.rooms[adjacent].walls.size()',S)
 def test_wall_material_scope_remains_local(self):
  self.assertIn('} portalMasonry(hasValidPortalNeighbor &&',S)
  self.assertIn('~PortalMasonryScope(){gothicMasonryRoom=previous;}',S)
