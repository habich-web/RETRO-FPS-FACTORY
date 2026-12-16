from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalSpandrelOwnership(unittest.TestCase):
 def test_portal_block_not_restricted_to_lower_id(self):
  self.assertIn('if(hasValidPortalNeighbor){',S)
 def test_mixed_ownership_uses_vaulted_room(self):
  self.assertIn('const bool ownsPortalSpandrel=mixedRoofOwnership ? thisVault : int(i)<resolvedWallNeighbor;',S)
 def test_ownership_guard(self):
  self.assertIn('if(ownsPortalSpandrel && sectorVaultSeamsVisible',S)
 def test_spandrel_audit(self):
  self.assertIn('PORTAL_SPANDREL_OWNER: room=%zu neighbor=%d',S)
 def test_reciprocal_protection_retained(self):
  self.assertIn('sectorArchitectureDiagnostic!=2 && matchingPortalEnvelope && !r.outdoor && !other.outdoor',S)
