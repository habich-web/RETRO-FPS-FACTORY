from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/"engine/src/renderer.cpp").read_text()
class RoofSilhouette(unittest.TestCase):
 def test_rib_geometry(self):
  self.assertIn("v2.410: segmented, slender diagonal roof ribs",S)
  self.assertIn("for(int segment=0;segment<32;++segment)",S)
  self.assertIn("const double width=.024+.008*(1.0-t0);",S)
  self.assertNotIn("for(int segment=0;segment<8;++segment)",S)
 def test_lantern_connections(self):
  self.assertIn("const double nextHalf=half-.036;",S)
  self.assertIn("std::min(x0,x1)-.019,low+.020",S)
 def test_version(self):
  self.assertEqual((R/"VERSION").read_text().strip(),"2.410.0")
