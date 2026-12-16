from pathlib import Path
import unittest
SOURCE=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class VaultLattice(unittest.TestCase):
 def test_ceiling_bounds(self):
  self.assertIn("vaultLow=archTop+.045",SOURCE)
  self.assertIn("std::min(room.ceil-.095,vaultLow+.105)",SOURCE)
 def test_not_solid_ceiling(self):
  self.assertIn("for(int rib=-1;rib<=1;++rib)",SOURCE)
  self.assertIn("for(int cross=0;cross<3;++cross)",SOURCE)
 def test_only_when_validated(self):
  self.assertIn("vaultHigh>vaultLow+.035 && vaultReach>.30",SOURCE)
  self.assertIn("wallDepth>1.40 && wallDepth<3.10",SOURCE)
 def test_ab_toggle(self):
  a=SOURCE.index("if(!hideAssemblyMeshes){",SOURCE.index("if(assemblySafe){"))
  b=SOURCE.index("} // draw-time A/B toggle",a)
  self.assertTrue(a<SOURCE.index("coordinated high-level vault lattice",a)<b)
if __name__=="__main__":unittest.main()
