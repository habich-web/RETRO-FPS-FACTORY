from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class PortalSpandrelMaterialAudit(unittest.TestCase):
 def test_mixed_seam_uses_structural_masonry(self):
  self.assertIn('const int seamMaterial=mixedRoofOwnership ? 6 : wall.material;',S)
  self.assertIn('wallQuad(c0,c1,b0,b1,renderTop0,renderTop1,seamMaterial,art);',S)
 def test_both_faces_share_material(self):
  self.assertIn('wallQuad(c1+nudge,c0+nudge,b1,b0,renderTop1,renderTop0,seamMaterial,art);',S)
 def test_result_reports_submitted_geometry(self):
  self.assertIn('PORTAL_SPANDREL_RESULT: room=%zu neighbor=%d mixed=%d faces=%u',S)
  self.assertIn('spandrelMinZ=std::min(spandrelMinZ,std::min(b0,b1));',S)
 def test_protects_portal_opening(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop);',S)
