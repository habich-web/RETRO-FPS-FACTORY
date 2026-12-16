from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class Clearance(unittest.TestCase):
 def test_arch_band_inside_masonry(self):
  b=S[S.index('void portalVoussoir('):S.index('void drawDoorPortal(')]
  self.assertIn('const double sign=du>=0?1.0:-1.0',b)
  self.assertIn('const double h[4]={h0,h1,h1+nh,h0+nh}',b)
  self.assertNotIn('thickness*.5',b)
 def test_both_imposts_recessed(self):
  b=S[S.index('void drawDoorPortal('):S.index('void drawWindowSector(')]
  self.assertIn('start-.012,.760,depth0-.015',b)
  self.assertIn('depth0-.015,.760,end-.08',b)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.436.0')
