from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class PortalVoussoirs(unittest.TestCase):
 def test_closed_slope_prism(self):
  b=S[S.index('void portalVoussoir('):S.index('void drawDoorPortal(')]
  self.assertIn('glBegin(GL_QUADS)',b)
  self.assertIn('h1+thickness',b)
  self.assertIn('if(alongX)',b)
 def test_portal_has_twenty_four_jointed_stones(self):
  b=S[S.index('void drawDoorPortal('):S.index('void drawWindowSector(')]
  self.assertIn('constexpr int kVoussoirs=12',b)
  self.assertIn('for(int side=0;side<2;++side)',b)
  self.assertIn('portalVoussoir(u0,u1,h0,h1',b)
  self.assertIn('portalSpandrel(start,middle',b)
  self.assertIn('portalSpandrel(end,middle',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.431.0')
