import unittest
from pathlib import Path
class PropSafety(unittest.TestCase):
 def test_props_never_occupy_walkable_cells(self):
  src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
  self.assertIn('void drawAmbientProp(const World& w',src)
  self.assertIn('if(w.solid(nx,ny))continue;',src)
  self.assertIn('wallMountedBox(x,y,face,.32,.68,.004,.032,.70,.88)',src)
  self.assertNotIn('drawAmbientProp(x,y,combat.profile.palette',src)
  self.assertEqual(src.count('drawAmbientProp(w,x,y,combat.profile.palette'),1)
if __name__=='__main__':unittest.main()
