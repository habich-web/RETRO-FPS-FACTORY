import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class VaultSeamOwnerTests(unittest.TestCase):
 def test_vault_seam_uses_resolved_portal(self):
  self.assertIn("if(hasValidPortalNeighbor && int(i)<resolvedWallNeighbor){", SRC)
  self.assertIn("const auto& other=w.rooms[resolvedWallNeighbor];", SRC)
 def test_no_raw_neighbor_seam_owner(self):
  self.assertNotIn("if(wall.neighbor>=0 && static_cast<size_t>(wall.neighbor)<w.rooms.size() && int(i)<wall.neighbor)",SRC)
 def test_closed_door_supported_and_finite(self):
  self.assertIn("if(back.neighbor!=int(i) && back.neighbor!=-1)return false;",SRC)
  self.assertIn("std::isfinite(x.x)&&std::isfinite(x.y)",SRC)
if __name__=="__main__": unittest.main()
