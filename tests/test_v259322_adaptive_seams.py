from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
S=(ROOT/'engine/src/sector_demo.cpp').read_text()
class AdaptiveSeamTests(unittest.TestCase):
 def test_shared_heightfield(self):
  self.assertIn('const double za=zAt(a),zb=zAt(b);',S)
  self.assertIn('v(b,zb+.025)',S)
 def test_portal_clearance(self):
  self.assertIn('portal?std::max(spring,boundary.lintel):spring',S)
  self.assertIn('const bool portal=boundary.neighbor>=0;',S)
 def test_no_unscoped_world_lookup(self):
  start=S.index('// v2.59.322: Profile-following')
  end=S.index('glDisable(GL_TEXTURE_2D);',start)
  self.assertNotIn('w.rooms',S[start:end])
 def test_version(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.326')
if __name__=='__main__':unittest.main()
