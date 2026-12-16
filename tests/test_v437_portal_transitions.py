from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PortalTransitions(unittest.TestCase):
 def test_real_portal_ownership(self):
  b=S[S.index('void drawDoorPortal('):S.index('void drawWindowSector(')]
  self.assertIn('const auto portal=findPortalAssembly(w,x,y)',b)
  self.assertIn('if(portal.valid)',b)
 def test_two_shaft_faces_and_courses(self):
  b=S[S.index('// v2.437: portal-to-wall transition'):S.index('// A stone seam at the apex')]
  self.assertIn('for(int flank=0;flank<2;++flank)',b)
  self.assertIn('for(int course=0;course<9;++course)',b)
  self.assertIn('for(int band=0;band<2;++band)',b)
  self.assertIn('if(alongX)',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.437.0')
