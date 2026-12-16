from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
class VaultOwnershipTests(unittest.TestCase):
 def test_rectangular_owner_rejects_invalid_heights(self):
  b=S.split('bool roomHasVaultCanopy(',1)[1].split('bool roomUsesAdaptiveVault(',1)[0]
  self.assertIn('!std::isfinite(r.floor)',b)
  self.assertIn('!std::isfinite(r.ceil)',b)
  self.assertIn('!std::isfinite(wall.b.x)',b)
 def test_adaptive_owner_rejects_invalid_heights_and_vertices(self):
  b=S.split('bool roomUsesAdaptiveVault(',1)[1].split('sector::V roomFacingNormal',1)[0]
  self.assertIn('!std::isfinite(r.ceil)',b)
  self.assertIn('!std::isfinite(w.b.y)',b)
 def test_planar_ceiling_has_same_ownership_gate(self):
  self.assertIn('if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;',S)
if __name__=='__main__':unittest.main()
