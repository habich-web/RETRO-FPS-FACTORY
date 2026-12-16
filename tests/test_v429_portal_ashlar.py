from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class Ashlar(unittest.TestCase):
 def test_closed_six_faces(self):
  t=S[S.index('void gothicPortalAshlar('):S.index('void drawDoorPortal(')]
  self.assertIn('for(int face=0;face<2;++face)',t)
  self.assertIn('for(int i=0;i<4;++i)',t)
  self.assertIn('glBegin(GL_QUADS)',t)
  self.assertIn('if(alongX)vertex(u,h,d);else vertex(d,h,u);',t)
 def test_portal_uses_solid_ashlar(self):
  t=S[S.index('v2.429: closed extruded Gothic mouldings'):S.index('A restrained central keystone aligns')]
  self.assertIn('gothicPortalAshlar(foot,spring,mid,crown,depth0,depth1,band,alongX)',t)
  self.assertNotIn('glBegin(GL_QUADS)',t)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.429.0')
