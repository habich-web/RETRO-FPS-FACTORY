from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class ArchitectureBatch(unittest.TestCase):
 def test_release(self):self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.214')
 def test_menu(self):self.assertIn('v2.59.210 - START HERE',(ROOT/'START_HERE.bat').read_text())
 def test_roof_profile(self):
  s=(ROOT/'engine/src/cathedral_geometry.hpp').read_text();self.assertIn('std::min(5.40,height*.43)',s);self.assertIn('ceiling-rise-0.32',s)
 def test_ornament_preserves_door_guard(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text();self.assertIn('if(wall.neighbor>=0 || doorway)continue;',s)
 def test_roof_geometry_audited(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text();self.assertEqual(s.count('PrimitivePassScope roofAudit("vault_roof_geometry");'),2)
 def test_tool_does_not_claim_visibility(self):self.assertIn('SUBMISSION_AUDIT_NOT_PIXEL_VISIBILITY',(ROOT/'tools/roof_visibility_audit.py').read_text())
if __name__=='__main__':unittest.main()
