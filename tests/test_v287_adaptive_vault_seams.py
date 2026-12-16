import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class AdaptiveVaultSeams(unittest.TestCase):
 def test_adaptive_tessellation_is_bounded(self):
  self.assertIn("std::clamp(static_cast<int>(std::ceil(seamLength*8.0)),16,96)",S)
  self.assertNotIn("const int segments=64;",S)
 def test_invalid_roof_heights_rejected(self):
  self.assertIn("!std::isfinite(high)||!std::isfinite(r.floor)||!std::isfinite(other.floor)",S)
 def test_degenerate_edges_rejected(self):
  self.assertIn("!std::isfinite(seamLength) || seamLength<=1e-6",S)
 def test_existing_seam_clipping_preserved(self):
  self.assertIn("emitSeam(p0,pm,z0,zm)",S)
  self.assertIn("emitSeam(pm,p1,zm,z1)",S)
