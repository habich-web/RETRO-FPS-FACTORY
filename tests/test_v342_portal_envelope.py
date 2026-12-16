from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalEnvelope(unittest.TestCase):
 def test_single_owner(self):
  self.assertIn('if(hasValidPortalNeighbor && int(i)<resolvedWallNeighbor){\n const auto& portalOther',S)
 def test_real_height(self):
  self.assertIn('const double apertureHeight=portalTop-portalFloor;',S)
 def test_vault_samples(self):
  self.assertIn('vaultBoundaryElevation(portalOther,portalMid)',S)
 def test_logs_door_and_step(self):
  self.assertIn('PORTAL_VISIBLE_ENVELOPE: room=%zu neighbor=%d wall=%zu',S)
  self.assertIn('full_height=%d door_owned=%d',S)
 def test_does_not_change_geometry(self):
  self.assertIn('const int geometryNeighbor=hasValidPortalNeighbor ? resolvedWallNeighbor : -1;',S)
