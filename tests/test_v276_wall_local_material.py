import pathlib, unittest
SOURCE=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class WallLocalMaterialTests(unittest.TestCase):
 def test_room_wide_override_removed(self):
  self.assertNotIn('cathedralThresholdRoom',SOURCE)
 def test_reciprocal_door_bounds(self):
  self.assertIn('const auto validDoorWall=',SOURCE)
  self.assertIn('remote<0 || static_cast<size_t>(remote)>=w.rooms[adjacent].walls.size()',SOURCE)
 def test_scope_local(self):
  self.assertIn('} portalMasonry(hasValidPortalNeighbor &&',SOURCE)
  self.assertIn('~PortalMasonryScope(){gothicMasonryRoom=previous;}',SOURCE)
 def test_closed_door_resolver(self):
  self.assertIn('const int doorNeighbor=validDoorWall(door,wallIndex);',SOURCE)
if __name__=='__main__':unittest.main()
