from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class FacadeOwnership(unittest.TestCase):
 def test_legacy_overlays_removed(self):
  self.assertNotIn('v2.395: Three-layer clerestory tracery',S)
  self.assertNotIn('stoneBox(px-.40,.849,pz-.13,px+.40,.866,pz+.13)',S)
  self.assertNotIn('Twin lancets are assembled from short stepped stones',S)
 def test_sloping_gable_shoulders(self):
  self.assertIn('v2.418: sloped gable shoulders',S)
  self.assertIn('cx+lateral*.52,.824,cy+sign*3.42',S)
  self.assertNotIn('const double along=sign*(2.48+.235*step)',S)
 def test_modern_window_owner_retained(self):
  for phrase in ('v2.401: paired open tracery','v2.414: genuinely pointed arch','v2.415: paired pitched hood moulds','v2.417: directional, tapered flying arches'):
   self.assertIn(phrase,S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.418.0')
