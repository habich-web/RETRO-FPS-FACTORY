from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class MonumentalArchitecture(unittest.TestCase):
 def test_tall_naves(self):
  s=(ROOT/'engine/src/sector_world.cpp').read_text()
  self.assertIn('landmark?15.0+roll(rng,0,4)*.85',s)
  self.assertIn('landmark?14.0+roll(rng,0,4)*.85',s)
 def test_portals_still_share_edges(self):
  s=(ROOT/'engine/src/sector_world.cpp').read_text()
  self.assertIn('connect(w,previousSpine,previousRight,index,leftWall)',s)
  self.assertIn('connect(w,index,attach,annexId,0)',s)
 def test_roof_crown_scales_with_room_height(self):
  s=(ROOT/'engine/src/cathedral_geometry.hpp').read_text()
  self.assertIn('std::min(5.40,height*.43)',s)
  self.assertIn('ceiling-rise-0.32',s)
 def test_release(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.214')
if __name__=='__main__': unittest.main()
