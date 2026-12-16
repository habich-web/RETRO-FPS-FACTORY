from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class VaultPortalPalette(unittest.TestCase):
 def test_neighbor_vault_inherits_stone(self):
  start=S.index('} portalMasonry((hasValidPortalNeighbor &&')
  chunk=S[start:start+1300]
  self.assertIn('roomHasVaultCanopy(w.rooms[resolvedWallNeighbor])',chunk)
  self.assertIn('roomUsesAdaptiveVault(w.rooms[resolvedWallNeighbor])',chunk)
 def test_local_vault_inherits_stone(self):
  start=S.index('} portalMasonry((hasValidPortalNeighbor &&')
  self.assertIn('roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)',S[start:start+500])
 def test_portal_scope_restores_previous_material(self):
  self.assertIn('~PortalMasonryScope(){gothicMasonryRoom=previous;}',S)
 def test_only_valid_portal_neighbor(self):
  self.assertIn('const bool hasValidPortalNeighbor=resolvedWallNeighbor>=0',S)
