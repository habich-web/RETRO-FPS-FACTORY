import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalCoverage(unittest.TestCase):
 def test_all_candidate_logging(self): self.assertIn('PORTAL_SPANDREL_COVERAGE: room=%zu neighbor=%d owner=%d',S)
 def test_ownership_reason(self): self.assertIn('"non_owner":"candidate_owner"',S)
 def test_reciprocal_count(self): self.assertIn('reciprocal_count=%zu vaulted_a=%d vaulted_b=%d mixed=%d',S)
 def test_roof_envelope(self): self.assertIn('potential_upper_height=%.3f reason=%s',S)
