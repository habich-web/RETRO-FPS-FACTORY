"""Source-level grid seam and shared-render-path regression, v2.59.299."""
from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
class RoofGridSeams(unittest.TestCase):
 def test_four_shared_integer_corners(self):
  for t in ('backingHeight(x,y)','backingHeight(x+1,y)','backingHeight(x,y+1)','backingHeight(x+1,y+1)'):
   self.assertIn(t,s)
 def test_consistent_sampling_rule(self):
  self.assertIn('std::nextafter(double(gx),-INFINITY)',s)
  self.assertIn('std::nextafter(double(gy),-INFINITY)',s)
  self.assertNotIn('backingHeight(x+1-0.00001',s)
 def test_near_far_share_same_mesh(self):
  self.assertEqual(s.count('drawOwnedRoofBackingTile(w,x,y,'),2)
 def test_depth_test_kept(self):
  self.assertIn('glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL)',s)
if __name__=='__main__': unittest.main()
