from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class HotPath(unittest.TestCase):
 def test_single_ceiling_collision_query(self):
  a=S.index('// v2.445: compute portal/ceiling eligibility')
  b=S.index('// v0.9.74: close ALL exposed sides',a)
  block=S[a:b]
  self.assertEqual(block.count('architectureSolids(w,x,y).empty()'),1)
  self.assertIn('if(localCeilingClear)',block)
  self.assertIn('else if(localCeilingClear)',block)
 def test_portals_skipped_on_solid_and_outdoor(self):
  self.assertIn("if(!outdoor(w,x,y) && !w.solid(x,y) && w.rows[y][x]=='.')",S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.445.0')
