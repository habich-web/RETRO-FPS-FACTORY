import pathlib,unittest
S=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class HeightSeam(unittest.TestCase):
 def test_two_sided(self):
  self.assertIn("wall.b+offset,wall.a+offset,courseBottom,courseBottom",S)
 def test_degenerate_rejection(self):
  self.assertIn("std::isfinite(edgeLen) && edgeLen>1e-6",S)
 def test_reciprocal_guard(self):
  self.assertIn("if(matchedPhysicalPortal && !eitherVault",S)
 def test_no_above_ceiling_extension(self):
  self.assertIn("const double courseTop=upperCeil;",S)
