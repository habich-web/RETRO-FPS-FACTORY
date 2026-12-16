from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class PortalProfiles(unittest.TestCase):
 def test_continuous_profile(self):
  a=S.index('v2.428: face-mounted continuous Gothic hood mouldings')
  b=S.index('A restrained central keystone aligns',a)
  t=S[a:b]
  self.assertIn('glBegin(GL_QUADS)',t)
  self.assertIn('for(int course=0;course<2;++course)',t)
  self.assertIn('for(int side=-1;side<=1;side+=2)',t)
  self.assertNotIn('for(int part=0;part<18;++part)',t)
  self.assertNotIn('architecturalTexturedBox(',t)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.428.0')
