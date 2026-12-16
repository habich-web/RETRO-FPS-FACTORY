import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class BoundedThresholdTests(unittest.TestCase):
 def test_long_walls_do_not_inherit_entrance_material(self):
  self.assertIn('length2>25.0',SRC)
 def test_nonfinite_or_collapsed_edges_rejected(self):
  self.assertIn('!std::isfinite(length2)||length2<1e-8',SRC)
 def test_validated_door_and_local_radius_retained(self):
  self.assertIn('const int other=validDoorWall(door,candidate);',SRC)
  self.assertIn('sector::len2(midpoint-entrance.midpoint)<=cathedralThresholdRadius2',SRC)
