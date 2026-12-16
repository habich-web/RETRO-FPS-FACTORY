from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class OcclusionContract(unittest.TestCase):
 def test_capture_mode_in_real_executable(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('RETRO_FPS_CAPTURE_ARCH_MODE',s)
  self.assertIn('static int sectorArchitectureDiagnostic=captureArchitectureMode()',s)
 def test_identical_camera_capture(self):
  s=(ROOT/'tools/audit_architecture_occlusion.py').read_text()
  self.assertIn('"--capture-yaw-deg",str(yaw)',s)
  self.assertIn('"--capture-cathedral-room",str(room)',s)
 def test_one_click_identity_current(self):
  s=(ROOT/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text()
  self.assertIn('RETRO FPS FACTORY 2.59.177',s)
 def test_no_redundant_configure(self):
  s=(ROOT/'tools/build_msvc_cmd.bat').read_text()
  self.assertNotIn('"%CMAKE_EXE%" -S "%ROOT%" -B "%BUILD%" -DBUILD_TESTING=ON',s)
if __name__=='__main__':unittest.main()
