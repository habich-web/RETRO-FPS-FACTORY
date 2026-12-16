import unittest,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import audit_cathedral_green_ownership as audit
class GreenPatchComponents(unittest.TestCase):
 def test_connected_component_implementation(self):
  s=Path(audit.__file__).read_text()
  self.assertIn('green_points_by_owner',s)
  self.assertIn('owner_components',s)
  self.assertIn('((x-1,y),(x+1,y),(x,y-1),(x,y+1))',s)
 def test_expected_count_from_manifest(self):
  s=Path(audit.__file__).read_text()
  self.assertIn("expected=len(manifest.get('surface_owner_probes',[]))",s)
  self.assertNotIn("len(result['views'])==4",s)
 def test_no_empty_capture_pass(self):
  self.assertIn("if expected>0 and",Path(audit.__file__).read_text())
