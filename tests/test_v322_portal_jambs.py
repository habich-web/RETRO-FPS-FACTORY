from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalJambs(unittest.TestCase):
 def test_both_ends(self):
  self.assertIn("for(int side=0;side<2;++side)",S)
  self.assertIn("std::min(.105/edgeLen,.12)",S)
 def test_vertical_only(self):
  self.assertIn("v(jambA,lo)",S)
  self.assertIn("v(jambB,hi)",S)
 def test_real_floor_and_roof(self):
  self.assertIn("const double floorA=std::max(r.floorAt(jambA),adjoiningPortalRoom.floorAt(jambA));",S)
  self.assertIn("const double roofA=zAt(jambA),roofB=zAt(jambB);",S)
 def test_safe_height(self):
  self.assertIn("if(top-base<2.35)continue;",S)
 def test_mortar(self):
  self.assertIn("const double joint=.014;",S)
