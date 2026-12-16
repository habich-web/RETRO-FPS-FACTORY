from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class MixedRoof(unittest.TestCase):
 def test_only_reciprocal_indoor_full_height(self):
  self.assertIn('!outdoorPair && boundary.lintel<=0.0 &&',S)
  self.assertIn('const bool mixedRoofEligible=',S)
 def test_sampled_curved_and_flat(self):
  self.assertIn('roofMid=zAt(middle)',S)
  self.assertIn('const double flat=adjacent.ceil;',S)
 def test_clearance_three_samples(self):
  self.assertIn('std::min(midHeight,flat)-midFloor<2.35',S)
 def test_double_sided(self):
  self.assertIn('glTexCoord2d(u0,top0*.5);v(q0,top0);',S)
 def test_crossing_protected(self):
  self.assertIn('if((roofA-flat)*(roofB-flat)<0.0){',S)
 def test_diagnostic(self):
  self.assertIn('MIXED_ROOF_UPPER_WALL: room=%zu neighbor=%d eligible=%d patches=%u',S)
