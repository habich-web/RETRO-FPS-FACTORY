from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PointedArches(unittest.TestCase):
 def test_beam_defined_before_use(self):
  self.assertLess(S.index('const auto stoneBeam='),S.index('v2.414: genuinely pointed arch'))
 def test_lancet_slopes(self):
  self.assertIn('stoneBeam(cx+foot,.818,cy+fixed,',S)
  self.assertIn('stoneBeam(cx+fixed,.818,cy+foot,',S)
  self.assertNotIn('Stepped open arch: five short blocks',S)
 def test_gables(self):
  self.assertIn('v2.414: continuous sloping gable profiles',S)
  self.assertIn('cx+center+flank*.03,1.000',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.414.0')
