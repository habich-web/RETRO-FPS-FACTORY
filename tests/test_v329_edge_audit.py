from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class EdgeAudit(unittest.TestCase):
 def test_per_edge_log(self):
  self.assertIn("VAULT_EDGE_AUDIT: room=%zu neighbor=%d length=%.3f",S)
 def test_three_samples(self):
  self.assertIn("auditRoofGap(boundary.a)",S)
  self.assertIn("auditRoofGap((boundary.a+boundary.b)*.5)",S)
  self.assertIn("auditRoofGap(boundary.b)",S)
 def test_invalid_explicit(self):
  self.assertIn('maxGap<0.0?"invalid"',S)
 def test_no_unconditional_wall_creation(self):
  self.assertIn('if(boundary.lintel<=0.0){\n    const auto auditRoofGap=',S)
 def test_aggregate_retained(self):
  self.assertIn("VAULT_BOUNDARY_AUDIT: room=%zu",S)
