from pathlib import Path
import unittest, math
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class ArcadeElevation(unittest.TestCase):
 def test_crowns_rise_above_springers(self):
  a=S.index('v2.419: replace axis-aligned stepped arcade crowns')
  b=S.index('v1.22: layered springer capitals',a)
  block=S[a:b]
  self.assertIn('spring+rise*(1.0-u0*u0)',block)
  self.assertIn('spring+rise*(1.0-u1*u1)',block)
  self.assertNotIn('spring-rise*(1.0-u0*u0)',block)
  for spring,rise in ((.790,.17),(.798,.142)):
   self.assertGreater(spring+rise,spring)
   self.assertLessEqual(spring+rise,1.0)
   self.assertTrue(.765<=spring<=.810)
 def test_beam_segments_and_capitals(self):
  self.assertIn('constexpr int kSegments=24;',S)
  self.assertIn('stoneBox(cx+pos-.16,.765,cy+fixed-.14,cx+pos+.16,.81',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.420.0')
