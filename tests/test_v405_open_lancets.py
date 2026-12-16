from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/"engine/src/renderer.cpp").read_text()
class OpenLancets(unittest.TestCase):
 def test_no_opaque_inset(self):
  self.assertIn("v2.405: retain the lancet's open center",S)
  self.assertNotIn("stoneBox(cx+along-.055,.722,cy+recess-.007",S)
  self.assertIn("for(int edge=-1;edge<=1;edge+=2)",S)
 def test_old_glazing_retained(self):
  self.assertIn("for(int bar=0;bar<3;++bar)",S)
 def test_version(self):
  self.assertEqual((R/"VERSION").read_text().strip(),"2.409.0")
