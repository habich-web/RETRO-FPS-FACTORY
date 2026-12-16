from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
class CmdStartup(unittest.TestCase):
 def setUp(self): self.s=(R/'BUILD_ONLY.bat').read_text()
 def test_cmd_first_logging(self): self.assertLess(self.s.index('>"%LOG%"'),self.s.index('powershell.exe -NoProfile -File'))
 def test_error_capture(self): self.assertIn('>>"%LOG%" 2>&1',self.s)
 def test_failure_report(self): self.assertIn('build_diagnostics_v09494.txt',self.s); self.assertIn(':report_failure',self.s)
 def test_persistent_window(self): self.assertGreaterEqual(self.s.count('pause >nul'),2)
 def test_policy_respected(self):
  self.assertIn('Get-ExecutionPolicy',self.s)
  self.assertNotIn('powershell.exe -ExecutionPolicy Bypass',self.s)
  self.assertNotIn('Set-ExecutionPolicy',self.s)
 def test_no_launch(self): self.assertNotIn('LAUNCH_GAME.bat',self.s); self.assertNotIn('retro_fps.exe',self.s)
 def test_legacy_entrypoint(self): self.assertIn('BUILD_ONLY.bat',(R/'BUILD_AND_LAUNCH.bat').read_text())
