from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class MixedRoofEligibility(unittest.TestCase):
 def test_not_restricted_by_neighbor_material(self):
  self.assertIn("const bool mixedRoofEligible=!outdoorPair && boundary.lintel<=0.0 &&",S)
  self.assertNotIn("isGothicMasonryKind(adjacent.kind) &&\n       std::isfinite(adjacent.ceil)",S)
 def test_every_indoor_unpaired_reports(self):
  self.assertIn("MIXED_ROOF_UPPER_WALL: room=%zu neighbor=%d eligible=%d patches=%u",S)
 def test_rejections_counted(self):
  self.assertIn("++mixedRoofClearanceRejected;continue;",S)
  self.assertIn("++mixedRoofCrossingRejected;continue;",S)
 def test_protects_clearance(self):
  self.assertIn("std::min(midHeight,flat)-midFloor<2.35",S)
 def test_reciprocity_precedes_mixed_geometry(self):
  self.assertLess(S.index("if(!reciprocal){",S.index("unsigned sharedVaultJoints")),S.index("const bool mixedRoofEligible"))
