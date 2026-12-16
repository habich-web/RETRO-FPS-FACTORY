from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class WallNeighborCache(unittest.TestCase):
 def test_wall_branch_has_immutable_neighbor_cache(self):
  a=S.index('  if(w.solid(x,y)){',S.index('const float distanceShade')-500)
  b=S.index('  }else{\n   const int zone=spatialZone',a)
  block=S[a:b]
  for n in ('wallWest','wallEast','wallNorth','wallSouth'):
   self.assertIn(n+'=w.solid(',block)
   self.assertGreater(block.count(n),15)
  self.assertEqual(block.count('w.solid(x-1,y)'),1)
  self.assertEqual(block.count('w.solid(x+1,y)'),1)
  self.assertEqual(block.count('w.solid(x,y-1)'),1)
  self.assertEqual(block.count('w.solid(x,y+1)'),1)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.452.0')
