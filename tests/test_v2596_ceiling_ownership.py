from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class CeilingOwnershipRegression(unittest.TestCase):
 def test_vault_roof_not_distance_culled(self):
  self.assertIn('distanceSquared>70.*70. && !roomHasVaultCanopy(r) && !roomUsesAdaptiveVault(r)',SOURCE)
 def test_flat_surface_collinear_cleanup(self):
  section=SOURCE.split('void surface(')[1].split('// v0.74:')[0]
  self.assertIn('removedCollinear',section)
  self.assertIn('ids.erase(ids.begin()+k)',section)
 def test_vault_remains_single_owner(self):
  self.assertIn('if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;',SOURCE)
if __name__=='__main__':unittest.main()
