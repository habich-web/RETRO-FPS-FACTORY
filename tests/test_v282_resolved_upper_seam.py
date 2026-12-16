import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class UpperSeamTests(unittest.TestCase):
 def test_resolved_neighbor_controls_height_cap(self):
  block=SRC.split("// A portal aperture ends at the lower ceiling",1)[1].split("auto a=wall.a,b=wall.b;",1)[0]
  self.assertIn("if(hasValidPortalNeighbor",block)
  self.assertIn("w.rooms[resolvedWallNeighbor]",block)
  self.assertIn("int(i)<resolvedWallNeighbor",block)
 def test_geometric_reciprocity_required(self):
  block=SRC.split("// A portal aperture ends at the lower ceiling",1)[1].split("auto a=wall.a,b=wall.b;",1)[0]
  self.assertIn("matchedPhysicalPortal",block)
  self.assertIn("samePoint(back.a,wall.a)",block)
  self.assertIn("back.neighbor!=-1",block)
 def test_visibility_and_degenerate_guard(self):
  block=SRC.split("// A portal aperture ends at the lower ceiling",1)[1].split("auto a=wall.a,b=wall.b;",1)[0]
  self.assertIn("sectorSolidWallsVisible",block)
  self.assertIn("edgeLen>1e-6",block)
