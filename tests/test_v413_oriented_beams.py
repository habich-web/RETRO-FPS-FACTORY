from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class OrientedBeam(unittest.TestCase):
 def test_directional_prism(self):
  self.assertIn('v2.413: directional stone prism',S)
  self.assertIn('const double px=-dz/len*halfWidth,pz=dx/len*halfWidth;',S)
  self.assertIn('if(len<.000001)return;',S)
 def test_all_three_roof_paths(self):
  for part in ('stoneBeam(x0,y0,z0,x1,y1,z1,width,.018);','stoneBeam(x0,y0,z0,x1,y1,z1,w,.020);','stoneBeam(x0,y0,z0,x1,y1,z1,.020,.017);'):
   self.assertIn(part,S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.413.0')
