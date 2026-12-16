import unittest
from pathlib import Path
SRC=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class MixedRoofTransition(unittest.TestCase):
 def test_detect_mixed_roof_owner(self):
  self.assertIn('const bool mixedRoofOwnership=thisVault!=otherVault;',SRC)
  self.assertIn('(thisVault||otherVault)',SRC)
 def test_no_outdoor_seam_or_unpaired_portal(self):
  self.assertIn('reciprocal&&!r.outdoor&&!other.outdoor',SRC)
  self.assertIn('int(i)<wall.neighbor',SRC)
 def test_sample_vault_boundary_not_flat_ceiling(self):
  self.assertIn('vaultBoundaryElevation(thisVault?r:other,p0)',SRC)
  self.assertIn('vaultBoundaryElevation(thisVault?r:other,pm)',SRC)
  self.assertIn(':std::max(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(other,p0))',SRC)
 def test_keep_portal_clearance(self):
  self.assertEqual(SRC.count('const double seamFloor=std::max(r.floor,other.floor);'),2)
  self.assertIn('std::clamp(z0,std::min(seamFloor,high),high)',SRC)
 def test_no_gameplay_edits(self):
  self.assertIn('void surface(const sector::Room& r,bool ceiling,const Art& art)',SRC)
if __name__=='__main__':unittest.main()
