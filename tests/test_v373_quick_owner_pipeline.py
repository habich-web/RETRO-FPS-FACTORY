import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[1]
class QuickPipeline(unittest.TestCase):
 def test_quick_calls_capture(self):
  self.assertIn('python "tools\\\\capture_quick_surface_ownership.py"',(R/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text())
 def test_four_cameras(self):
  s=(R/'tools/capture_quick_surface_ownership.py').read_text()
  for x in ('cathedral_room27_junction','cathedral_room39_junction','cathedral_room27_junction_close','cathedral_room39_junction_close'):self.assertIn(x,s)
 def test_fail_closed_package(self):
  s=(R/'tools/package_cathedral_evidence.py').read_text()
  self.assertIn("attribution.get('status')!='MEASURED'",s)
  self.assertIn("len(probes)!=4",s)
 def test_stale_owner_deleted(self):
  self.assertIn("owner.unlink(missing_ok=True)",(R/'tools/capture_quick_surface_ownership.py').read_text())
