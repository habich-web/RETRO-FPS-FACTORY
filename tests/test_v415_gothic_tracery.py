from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class GothicTracery(unittest.TestCase):
 def test_pitched_hoods(self):
  self.assertIn("v2.415: paired pitched hood moulds",S)
  self.assertIn("const double hoodSpread=.158+.011*((design+side+bay+12)%4);",S)
  self.assertNotIn("stoneBox(cx+center-.325,.854,cy+fixed-.045,",S)
 def test_connected_rose(self):
  self.assertIn("for(int section=0;section<12;++section)",S)
  self.assertIn("for(int spoke=0;spoke<8;++spoke)",S)
  self.assertIn("const double roseY=.934;",S)
  self.assertNotIn("stoneBox(cx+u-.019,y-.008,cy+fixed-.035,",S)
 def test_beam_order(self):
  self.assertLess(S.index("const auto stoneBeam="),S.index("v2.415: paired pitched hood moulds"))
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.415.0")
