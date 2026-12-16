from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class PortalGeometry(unittest.TestCase):
 def test_slope_normal_thickness(self):
  b=S[S.index('void portalVoussoir('):S.index('void drawDoorPortal(')]
  for t in ('std::hypot(du,dh)','const double nu=-dh/length*thickness*.5','const double nh=du/length*thickness*.5','for(int i=3;i>=0;--i)v(i,d1)','for(int i=0;i<4;++i)'):
   self.assertIn(t,b)
  self.assertNotIn('h1+thickness',b)
 def test_both_spandrel_windings(self):
  b=S[S.index('void portalSpandrel('):S.index('void portalVoussoir(')]
  self.assertIn('if(edge<crown)',b)
  self.assertIn('}else{',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.435.0')
