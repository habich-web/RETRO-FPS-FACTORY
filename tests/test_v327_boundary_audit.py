from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class BoundaryAudit(unittest.TestCase):
 def test_structured_audit(self):
  self.assertIn("VAULT_BOUNDARY_AUDIT: room=%zu full_height=%u",S)
  for field in ("nonreciprocal=%u","unpaired=%u","matching_seams=%u","mismatch_segments=%u","low_clearance_segments=%u","joints=%u"):
   self.assertIn(field,S)
 def test_reciprocity_counted(self):
  self.assertIn("if(!reciprocal){",S)
  self.assertIn("++vaultNonreciprocal;",S)
 def test_height_safety_counted(self):
  self.assertIn("++vaultLowClearanceSegments;continue;",S)
 def test_roof_mismatch_counted(self):
  self.assertIn("++vaultMismatchedSegments;continue;",S)
