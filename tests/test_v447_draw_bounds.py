from pathlib import Path
import unittest,math
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class DrawBounds(unittest.TestCase):
 def test_bounded_world_loop(self):
  self.assertIn('constexpr int kWorldDrawMargin=55;',S)
  self.assertIn('for(int y=drawMinY;y<drawMaxY;++y)for(int x=drawMinX;x<drawMaxX;++x)',S)
  self.assertIn('const int drawMaxX=std::min(w.width()',S)
 def test_conservative_visibility_coverage(self):
  for camera in [-1.4,0,0.2,9.9,51.3,100.8]:
   lo=math.floor(camera)-55;hi=math.floor(camera)+56
   for tile in range(-110,220):
    center=tile+.5
    # 45 radius ceiling + 9 full-width footprint allowance
    if abs(center-camera)<=54:
     self.assertTrue(lo<=tile<hi,(camera,tile))
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.447.0')
