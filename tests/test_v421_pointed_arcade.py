from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PointedArcade(unittest.TestCase):
 def test_linear_pointed_crown(self):
  self.assertIn('spring+rise*(1.0-u0);',S)
  self.assertIn('spring+rise*(1.0-u1);',S)
  self.assertNotIn('spring+rise*(1.0-u0*u0);',S)
 def test_inner_impost_matches_arch(self):
  self.assertIn('const double pos=center+endpoint*.82;',S)
  self.assertIn('stoneBox(cx+pos-.052,.768,cy+fixed+inset-.038,',S)
  self.assertIn('stoneBox(cx+fixed+inset-.038,.768,cy+pos-.052,',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.421.0')
