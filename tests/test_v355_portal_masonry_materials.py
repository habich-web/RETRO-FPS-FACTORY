from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalMaterials(unittest.TestCase):
 def test_vault_detection_both_sides(self):
  self.assertIn('const bool gothicPortalMaterial=!r.outdoor',S)
  self.assertIn('roomHasVaultCanopy(w.rooms[resolvedWallNeighbor])',S)
 def test_structural_infill_uses_selected_material(self):
  self.assertIn('wallQuad(a,b,fa,fb,capA,capB,portalStructuralMaterial,art)',S)
 def test_jambs_use_selected_material(self):
  self.assertIn('wallQuad(a,a+offset,lowerA,innerA,upper,upper,portalJambMaterial,art)',S)
  self.assertIn('wallQuad(b-offset,b,innerB,lowerB,upper,upper,portalJambMaterial,art)',S)
 def test_ordinary_rooms_keep_original_jamb_material(self):
  self.assertIn('const int portalJambMaterial=gothicPortalMaterial?6:1;',S)
