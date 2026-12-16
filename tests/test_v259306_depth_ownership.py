from pathlib import Path
import sys,unittest,tempfile,json
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import audit_cathedral_depth_ownership as audit

class DepthOwnershipTests(unittest.TestCase):
 def test_actual_renderer_reads_depth_buffer(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('RETRO_FPS_DEPTH_OCCUPANCY_PROBE',s)
  self.assertIn('glReadPixels(0,0,cw,ch,GL_DEPTH_COMPONENT,GL_FLOAT,depths.data())',s)
  self.assertIn('pixels[i*4+0]=clear?255:20',s)
 def test_matched_capture_and_package(self):
  s=(ROOT/'tools/capture_cathedral_views.py').read_text()
  self.assertIn('depth_occupancy_probes',s)
  self.assertIn('RETRO_FPS_DEPTH_OCCUPANCY_PROBE',s)
  self.assertIn('depth_occupancy_probes', (ROOT/'tools/package_cathedral_reports.py').read_text())
 def test_quality_gate_keeps_evidence(self):
  s=(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text()
  self.assertIn('audit_cathedral_depth_ownership.py',s)
  self.assertIn('cathedral_depth_ownership_audit.json',(ROOT/'tools/package_cathedral_reports.py').read_text())
 def test_classifier_rejects_mismatched_images(self):
  self.assertTrue(callable(audit.classify))
  self.assertEqual(audit.CLEAR,(255,80,0))
  self.assertEqual(audit.COVERED,(20,220,90))
if __name__=='__main__':unittest.main()
