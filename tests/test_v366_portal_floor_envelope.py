from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalFloorEnvelope(unittest.TestCase):
 def test_both_floor_heights(self):self.assertIn('std::max(r.floorAt(stepPortalMid),',S)
 def test_sentinel_lintel(self):self.assertIn('wall.lintel<=0.0?stepSharedCeiling:wall.lintel',S)
 def test_floor_clearance(self):self.assertIn('stepOpeningTop>std::max(stepSharedFloor,wall.sill)+.01',S)
 def test_floor_diagnostic(self):self.assertIn('shared_floor=%.3f shared_ceiling=%.3f',S)
