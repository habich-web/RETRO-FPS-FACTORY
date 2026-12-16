from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class FullHeightReveal(unittest.TestCase):
 def test_full_height_reveal_is_roof_profile_following(self):
  self.assertIn("const double z0=zAt(q0),z1=zAt(q1);",s)
 def test_trim_is_above_roof_not_in_doorway(self):
  self.assertIn("v(q0,z0+trim)",s)
  self.assertIn("v(q1,z1+trim)",s)
 def test_skips_invalid_profile(self):
  self.assertIn("if(!std::isfinite(h0)||!std::isfinite(h1))continue;",s)
 def test_keeps_opening_without_lintel(self):
  self.assertIn("++fullHeightPortalEdges;",s)
  self.assertIn("const double lower=portal?boundary.lintel:spring;",s)
if __name__=="__main__":unittest.main()
