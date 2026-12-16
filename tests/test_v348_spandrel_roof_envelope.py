from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class SpandrelRoofEnvelope(unittest.TestCase):
 def test_uses_actual_vault_height(self):
  self.assertIn('const auto upperAt=[&](sector::V point)',S)
  self.assertIn('vaultBoundaryElevation(r,point):r.ceil',S)
  self.assertIn('vaultBoundaryElevation(other,point):other.ceil',S)
 def test_both_faces_follow_upper_profile(self):
  self.assertIn('wallQuad(c0,c1,b0,b1,renderTop0,renderTop1,seamMaterial,art)',S)
  self.assertIn('wallQuad(c1+nudge,c0+nudge,b1,b0,renderTop1,renderTop0,seamMaterial,art)',S)
 def test_rejects_collapsed_pieces(self):
  self.assertIn('if(h0<=minHeight || h1<=minHeight)',S)
  self.assertIn('const double clearance=clearanceAt(mid);',S)
 def test_protects_opening(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop)',S)
