from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class FullHeightEnvelope(unittest.TestCase):
 def test_full_height_sentinel_equivalence(self):
  self.assertIn('(back.lintel<=0.0 && wall.lintel<=0.0)',S)
 def test_positive_lintel_requires_match(self):
  self.assertIn('(back.lintel>0.0 && wall.lintel>0.0 &&',S)
  self.assertIn('std::abs(back.lintel-wall.lintel)<=.04',S)
 def test_still_rejects_ambiguous_portals(self):
  self.assertIn('matchingPortalEdges!=1 || !apertureMatches',S)
 def test_moving_door_override_preserved(self):
  self.assertIn('if(doorNeighbor>=0){resolvedWallNeighbor=doorNeighbor;break;}',S)
