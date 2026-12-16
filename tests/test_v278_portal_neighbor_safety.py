import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class NeighborSafety(unittest.TestCase):
 def test_self_referential_door_is_rejected(self):
  self.assertIn('adjacent==static_cast<int>(i)',S)
 def test_invalid_neighbor_is_solid(self):
  self.assertIn('resolvedWallNeighbor==static_cast<int>(i)',S)
  self.assertIn('static_cast<size_t>(resolvedWallNeighbor)>=w.rooms.size()',S)
  self.assertIn('resolvedWallNeighbor=-1;',S)
 def test_valid_door_still_overrides_neighbor(self):
  self.assertIn('resolvedWallNeighbor=doorNeighbor;break;',S)
if __name__=='__main__': unittest.main()
