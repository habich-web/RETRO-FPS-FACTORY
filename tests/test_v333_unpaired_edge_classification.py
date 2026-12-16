from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class UnpairedEdges(unittest.TestCase):
 def test_outdoor_is_not_missing_roof(self):
  self.assertIn('if(!outdoorPair)++vaultUnpaired;',S)
 def test_reason_and_neighbor(self):
  self.assertIn('VAULT_UNPAIRED_EDGE: room=%zu neighbor=%d reason=%s',S)
  self.assertIn('"neighbor_no_vault"',S)
 def test_nonreciprocal_diagnostics(self):
  self.assertIn('VAULT_NONRECIPROCAL_EDGE: room=%zu neighbor=%d length=%.3f',S)
 def test_geometry_not_bypassed(self):
  self.assertIn('if(!reciprocal){',S)
  self.assertIn('continue;',S)
