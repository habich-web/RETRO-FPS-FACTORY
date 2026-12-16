"""Shared roof/ordinary ceiling grid contract, v2.59.300."""
import unittest
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
class SharedCeilingEdges(unittest.TestCase):
 def test_one_sampler(self):
  self.assertEqual(s.count('double continuousCeilingGridHeight('),1)
  self.assertIn('std::nextafter(double(gx),-INFINITY)',s)
 def test_roof_uses_sampler(self):
  self.assertIn('std::max(1.012,continuousCeilingGridHeight(w,gx,gy)+0.012)',s)
 def test_flat_ceiling_uses_shared_vertices(self):
  a=s.index('if(roofOwner==0 && !outdoor(w,x,y))')
  b=s.index('if(roofOwner>0 && !outdoor(w,x,y))',a)
  self.assertEqual(s[a:b].count('continuousCeilingGridHeight(w,'),6)
 def test_owned_roof_still_uses_near_and_far(self):
  self.assertEqual(s.count('drawOwnedRoofBackingTile(w,x,y,'),2)
if __name__=='__main__':unittest.main()
