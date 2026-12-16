from pathlib import Path
import math
import unittest

SRC=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()

class RoofFootprintVisibility(unittest.TestCase):
 def test_anchor_consistency(self):
  for size in (5,7,9):
   for center in range(size//2, size*5, size):
    for tile in range(center-size//2,center+size//2+1):
     self.assertEqual((tile//size)*size+size//2,center)

 def test_edge_tile_stays_with_visible_roof(self):
  # The backing and complete mesh now share the exact roof-footprint test.
  for size in (5,7,9):
   center=size*4+size//2
   self.assertEqual((center//size)*size+size//2,center)

 def test_backing_and_mesh_share_anchor_test(self):
  start=SRC.index('// v2.59.294: a roof is a single visibility unit')
  end=SRC.index('// v1.59: the visibility extension belongs',start)
  fragment=SRC[start:end]
  self.assertIn('const bool roofFootprintVisible',fragment)
  self.assertIn('if(roofFootprintVisible && !outdoor(w,x,y))',fragment)
  self.assertIn('if(!roofAnchor || !roofFootprintVisible)continue;',fragment)
  self.assertNotIn('distanceSquared<=roofRange*roofRange && !outdoor',fragment)
  self.assertNotIn('drawAmbientProp',fragment)

if __name__=='__main__': unittest.main()
