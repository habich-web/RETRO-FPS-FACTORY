import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalGeometryConsistency(unittest.TestCase):
 def test_door_resolved_neighbor_drives_geometry(self):
  self.assertIn("const int geometryNeighbor=hasValidPortalNeighbor ? resolvedWallNeighbor : -1;",SRC)
  self.assertIn("if(geometryNeighbor<0)",SRC)
  self.assertIn("auto& n=w.rooms[geometryNeighbor]",SRC)
 def test_portal_header_uses_resolved_neighbor(self):
  self.assertIn("int(i)<geometryNeighbor && upper",SRC)
  self.assertNotIn("int(i)<wall.neighbor && upper",SRC)
 def test_doors_do_not_get_solid_backing(self):
  self.assertIn("!isDoorWall(i,wallIndex,game.doors)",SRC)
