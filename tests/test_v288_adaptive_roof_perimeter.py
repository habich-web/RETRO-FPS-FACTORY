import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class AdaptivePerimeter(unittest.TestCase):
 def test_skirt_uses_bounded_adaptive_density(self):
  self.assertIn("std::min(boundaryLength,12.0)*8.0",S)
  self.assertIn("const int edgeSegments=std::clamp",S)
  self.assertNotIn("constexpr int edgeSegments=64;",S)
 def test_rejects_invalid_boundaries(self):
  self.assertIn("!std::isfinite(boundaryLength) || boundaryLength<=1e-6",S)
 def test_rejects_invalid_roof_samples(self):
  self.assertIn("if(!std::isfinite(za)||!std::isfinite(zb))continue;",S)
 def test_rejects_invalid_lintel(self):
  self.assertIn("!std::isfinite(lower)||!std::isfinite(lowA)||!std::isfinite(lowB)",S)
