from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalStepPassMaterial(unittest.TestCase):
 def test_pass_isolation(self):
  self.assertIn('sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2 &&\n    upperCeil>lowerCeil+.015',S)
 def test_gothic_material_both_sides(self):
  self.assertIn('isGothicMasonryKind(r.kind)||',S)
  self.assertIn('isGothicMasonryKind(adjacent.kind))?6:wall.material',S)
 def test_both_faces_use_same_material(self):
  segment=S[S.index('const int capBays='):S.index('FLAT_PORTAL_STEP_BUILT:')]
  self.assertEqual(segment.count('capMaterial,art);'),2)
 def test_ownership_preserved(self):
  self.assertIn('matchedPhysicalPortalCount==1 && matchedPortalEnvelope',S)
