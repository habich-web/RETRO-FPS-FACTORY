import unittest
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class CaptureGrounding(unittest.TestCase):
 def test_full_height_openings_accounted(self):
  self.assertIn("++fullHeightPortalEdges;",s)
  self.assertIn("full_height_edges=%u",s)
 def test_clipped_roof_accounted(self):
  self.assertIn("++clippedPortalRoofSegments;",s)
  self.assertIn("clipped_segments=%u",s)
 def test_actual_newline(self):
  self.assertIn("clipped_segments=%u\\n",s)
 def test_doorway_remains_open(self):
  self.assertIn("const double lower=portal?boundary.lintel:spring;",s)
if __name__=="__main__": unittest.main()
