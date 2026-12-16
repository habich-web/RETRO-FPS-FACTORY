from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class SlopedPortalSeam(unittest.TestCase):
 def test_midpoint_floor(self):self.assertIn('r.floorAt(seamMid),other.floorAt(seamMid)',S)
 def test_full_height_sentinel(self):self.assertIn('fullHeightSeam=wall.lintel<=0.0 && reciprocalIt->lintel<=0.0',S)
 def test_shared_ceiling_protected(self):self.assertIn('fullHeightSeam?sharedCeiling:',S)
 def test_invalid_bound_guard(self):self.assertIn('seamLowerBound>=actualSeamTop-.015',S)
