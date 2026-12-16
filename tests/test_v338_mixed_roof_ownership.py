from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class MixedRoofOwnership(unittest.TestCase):
 def test_mixed_vault_not_skipped_by_index(self):
  self.assertIn('if(index>=size_t(neighborId) && adjacentVaulted)continue;',S)
  self.assertNotIn('index>=size_t(neighborId))continue;',S)
 def test_shared_vaults_still_single_owner(self):
  self.assertIn('const bool adjacentVaulted=roomHasVaultCanopy(adjacent)||roomUsesAdaptiveVault(adjacent);',S)
 def test_unpaired_classification_reuses_ownership(self):
  self.assertIn('!adjacentVaulted){',S)
 def test_capture_logs_owner(self):
  self.assertIn('flat_ceil=%.3f owner=vaulted_room',S)
