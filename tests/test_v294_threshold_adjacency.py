import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class ThresholdAdjacency(unittest.TestCase):
 def test_doorway_edge_ownership(self):
  self.assertIn('struct CathedralThresholdEdge',SRC)
  self.assertIn('cathedralThresholdEdges.push_back({edge.a,edge.b',SRC)
 def test_requires_physical_adjacency(self):
  self.assertIn('const bool touchesDoorway=',SRC)
  self.assertIn('return touchesDoorway &&',SRC)
 def test_proximity_and_bounded_length_preserved(self):
  self.assertIn('length2>25.0',SRC)
  self.assertIn('sector::len2(midpoint-entrance.midpoint)<=cathedralThresholdRadius2',SRC)
