from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]; S=(R/'engine/src/renderer.cpp').read_text()
class ButtressIntegration(unittest.TestCase):
 def test_beam_defined_before_buttresses(self):
  self.assertLess(S.index('const auto stoneBeam='),S.index('v2.398: single-pass flying buttress composition'))
 def test_rose_ring(self):
  self.assertIn('for(int section=0;section<16;++section)',S)
  self.assertNotIn('Open rose boss: eight voussoirs',S)
 def test_flying_arch(self):
  self.assertIn('for(int step=0;step<24;++step)',S)
  self.assertIn('stoneBeam(cx+along,y0,cy+radial0',S)
 def test_pilaster(self):
  self.assertIn('v2.417: wall-to-arch load path',S)
  self.assertIn('stoneBox(cx+along-.054,.615,cy+pierDepth-.046,',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.417.0')
