from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class BearingFinial(unittest.TestCase):
 def test_supported_bearings(self):
  self.assertIn('v2.412: an articulated bearing pier',S)
  self.assertIn('stoneBox(supportX-.048,.785,supportZ-.048,',S)
  self.assertIn('stoneBox(supportX-.060,.900,supportZ-.060,',S)
 def test_lantern_crown(self):
  self.assertIn('v2.412: lantern finial and open crown',S)
  self.assertIn('stoneBox(cx-.021,1.600,cy-.021,cx+.021,1.664,cy+.021);',S)
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.412.0")
