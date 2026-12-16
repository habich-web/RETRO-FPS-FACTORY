import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class DoorOwnership(unittest.TestCase):
 def test_invalid_door_cannot_own_wall(self):
  self.assertIn('if(validDoorWall(d,wallIndex)>=0){portalDoor=&d;break;}',S)
 def test_reciprocal_door_overrides_stale_neighbor(self):
  section=S[S.index('int resolvedWallNeighbor=wall.neighbor;'):S.index('const bool hasValidPortalNeighbor=',S.index('int resolvedWallNeighbor=wall.neighbor;'))]
  self.assertNotIn('if(resolvedWallNeighbor<0)',section)
  self.assertIn('resolvedWallNeighbor=doorNeighbor;break;',section)
 def test_bounds_checked_for_both_ends(self):
  self.assertIn('remote<0 || static_cast<size_t>(remote)>=w.rooms[adjacent].walls.size()',S)
if __name__=='__main__':unittest.main()
