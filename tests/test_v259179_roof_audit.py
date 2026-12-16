from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class RoofAuditTests(unittest.TestCase):
 def test_both_vaults_tagged(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('if(roomUsesAdaptiveVault(r)){\n  PrimitivePassScope roofAudit("vault_roof_geometry");',s)
  self.assertIn('if(roomHasVaultCanopy(r)){\n  PrimitivePassScope roofAudit("vault_roof_geometry");',s)
 def test_room_coverage_report(self):
  s=(ROOT/'tools/analyze_architecture_primitives.py').read_text()
  self.assertIn('vault_roof_primitives_by_room',s)
 def test_no_second_build(self):
  s=(ROOT/'tools/build_phase_summary.py').read_text()
  self.assertNotIn('subprocess',s)
 def test_version(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.179')
if __name__=='__main__':unittest.main()
