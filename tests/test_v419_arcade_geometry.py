from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class ArcadeGeometry(unittest.TestCase):
 def test_two_orders(self):
  self.assertIn('v2.419: replace axis-aligned stepped arcade crowns',S)
  self.assertIn('for(int order=0;order<2;++order)',S)
  self.assertIn('constexpr int kSegments=24;',S)
 def test_directional_arches(self):
  self.assertIn('stoneBeam(cx+a,y0,cy+depth,cx+b,y1,cy+depth,width,.024)',S)
  self.assertIn('stoneBeam(cx+depth,y0,cy+a,cx+depth,y1,cy+b,width,.024)',S)
  self.assertNotIn('Crown boss visually ties the two halves together.',S)
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.419.0")
