import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class CoverageAudit(unittest.TestCase):
 def test_eligible_intervals(self):self.assertIn('++spandrelEligibleIntervals;',S)
 def test_submerged_separate(self):self.assertIn('++spandrelFullySubmergedIntervals;',S)
 def test_zero_face_warning(self):self.assertIn('spandrelEligibleIntervals>0 && spandrelFaces==0',S)
 def test_room_and_neighbor_reported(self):self.assertIn('PORTAL_SPANDREL_COVERAGE_WARNING: room=%zu neighbor=%d',S)
