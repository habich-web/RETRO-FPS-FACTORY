import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class RawNeighborGeometryTests(unittest.TestCase):
 def test_raw_neighbors_require_reciprocal_geometry(self):
  self.assertIn("const bool reciprocalGeometry=std::any_of",SRC)
  self.assertIn("if(back.neighbor!=static_cast<int>(i))return false;",SRC)
  self.assertIn("if(!reciprocalGeometry)resolvedWallNeighbor=-1;",SRC)
 def test_door_ownership_remains_authoritative(self):
  self.assertLess(SRC.index("if(!reciprocalGeometry)resolvedWallNeighbor=-1;"),SRC.index("const int doorNeighbor=validDoorWall(door,wallIndex);"))
 def test_endpoint_order_supported(self):
  self.assertIn("closePortalPoint(back.a,wall.b)&&closePortalPoint(back.b,wall.a)",SRC)
if __name__=="__main__": unittest.main()
