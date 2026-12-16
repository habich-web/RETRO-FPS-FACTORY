from pathlib import Path
import math
import unittest
SRC=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()

def visible(size,cx,cy,px,py,radius=36):
    lowx=cx-size//2; lowy=cy-size//2
    nearx=min(max(px,lowx),lowx+size)
    neary=min(max(py,lowy),lowy+size)
    return (nearx-px)**2+(neary-py)**2<=radius**2

class RoofFootprintVisibility(unittest.TestCase):
 def test_nearest_footprint_boundary_and_corner(self):
  for size in (5,7,9):
   cx=size*4+size//2;cy=cx
   edge=cx-size//2
   self.assertTrue(visible(size,cx,cy,edge-36,cy+.5))
   self.assertFalse(visible(size,cx,cy,edge-36.01,cy+.5))
   self.assertTrue(visible(size,cx,cy,edge-25,edge-25))
   self.assertFalse(visible(size,cx,cy,edge-26,edge-26))
 def test_footprint_ownership_is_constant_for_every_tile(self):
  for size in (5,7,9):
   for cy in (size//2,size+size//2):
    for cx in (size//2,size+size//2):
     for y in range(cy-size//2,cy+size//2+1):
      for x in range(cx-size//2,cx+size//2+1):
       self.assertEqual((x//size)*size+size//2,cx)
       self.assertEqual((y//size)*size+size//2,cy)
 def test_renderer_shares_exact_footprint_predicate(self):
  start=SRC.index('v2.59.295: test the actual square roof footprint')
  end=SRC.index('// v1.59: the visibility extension belongs',start)
  fragment=SRC[start:end]
  for token in ('std::clamp(p.x,roofMinX,roofMaxX)','std::clamp(p.y,roofMinY,roofMaxY)','roofDx*roofDx+roofDy*roofDy<=visibleRadiusSquared','if(roofFootprintVisible && !outdoor(w,x,y))','if(!roofAnchor || !roofFootprintVisible)continue;'):
   self.assertIn(token,fragment)
  self.assertNotIn('roofRange',fragment)
if __name__=='__main__':unittest.main()
