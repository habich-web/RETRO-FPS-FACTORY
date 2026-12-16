from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class PlacementTelemetry(unittest.TestCase):
 def test_categories_and_summary(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  for term in ('ARCHITECTURE_DECORATION_PLACEMENT:', 'wall_rejected=%u', 'doorway_rejected=%u', 'neighbor_rejected=%u', 'placementReportEmitted', '++placementStats.accepted'):
   self.assertIn(term,s)
 def test_release(self):
  self.assertTrue((ROOT/'VERSION').read_text().strip().startswith('2.59.'))
if __name__=='__main__':unittest.main()
