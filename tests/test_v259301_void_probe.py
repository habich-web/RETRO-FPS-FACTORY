"""v2.59.301 regression: diagnostic probes are opt-in and upload-ready."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class VoidProbe(unittest.TestCase):
 def test_diagnostic_does_not_change_normal_clear(self):
  source=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('RETRO_FPS_VOID_PROBE',source)
  self.assertIn('if(probeUncoveredPixels)glClearColor(1.f,0.f,1.f,1.f)',source)
  self.assertIn('else glClearColor(skyR,skyG,skyB,1.f)',source)
 def test_same_camera_probes(self):
  source=(ROOT/'tools/capture_cathedral_views.py').read_text()
  self.assertIn("'--capture-pitch-deg','38'",source)
  self.assertIn("RETRO_FPS_VOID_PROBE='1'",source)
  self.assertIn("result['void_probes']",source)
 def test_packaged_with_audit(self):
  package=(ROOT/'tools/package_cathedral_reports.py').read_text()
  self.assertIn("'cathedral_void_probe_audit.json'",package)
  self.assertIn("views.get('void_probes',[])",package)
  script=(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text()
  self.assertIn('audit_cathedral_void_probe.py',script)
 def test_no_automatic_visual_approval(self):
  source=(ROOT/'tools/audit_cathedral_void_probe.py').read_text()
  self.assertIn("'visual_approval':'NOT_VERIFIED'",source)
if __name__=='__main__':unittest.main()
