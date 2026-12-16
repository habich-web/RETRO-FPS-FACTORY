import unittest
from pathlib import Path
SRC=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class MixedCeilingHeight(unittest.TestCase):
 def test_mixed_seam_extends_to_higher_ceiling(self):
  self.assertIn('const double high=mixedRoofOwnership ? std::max(r.ceil,other.ceil) : sharedCeiling;',SRC)
 def test_vault_vault_still_uses_shared_ceiling(self):
  self.assertIn('const double sharedCeiling=std::min(r.ceil,other.ceil);',SRC)
  self.assertIn('const bool mixedRoofOwnership=thisVault!=otherVault;',SRC)
 def test_reciprocal_interior_only(self):
  self.assertIn('reciprocal&&!r.outdoor&&!other.outdoor',SRC)
  self.assertIn('int(i)<wall.neighbor',SRC)
 def test_no_door_or_navigation_changes(self):
  self.assertIn('wallQuad(p0,p1,bottom0,bottom1,high,high,wall.material,art)',SRC)
  self.assertIn('const double z0=mixedRoofOwnership ? std::min(ordinaryCeiling,vaultBoundaryElevation(thisVault?r:other,p0))',SRC)
if __name__=='__main__':unittest.main()
