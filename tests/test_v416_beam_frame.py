from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class BeamFrame(unittest.TestCase):
 def test_three_dimensional_length(self):
  self.assertIn('std::sqrt(dx*dx+dy*dy+dz*dz)',S)
  self.assertIn('const bool vertical=std::abs(uy)>.90;',S)
  self.assertIn('const double qx=uy*pz-uz*py',S)
 def test_old_horizontal_basis_removed(self):
  self.assertNotIn('const double len=std::sqrt(dx*dx+dz*dz);',S)
  self.assertNotIn('const double px=-dz/len*halfWidth',S)
 def test_gable_open(self):
  self.assertNotIn('stoneBox(cx+center-.35,.871,cy+fixed-.030,',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.416.0')
