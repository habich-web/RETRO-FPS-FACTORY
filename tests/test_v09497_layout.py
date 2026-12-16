import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Workflow497(unittest.TestCase):
 def test_docs(self): self.assertTrue((ROOT/'docs/README_v0_9_47.md').exists())
 def test_reports(self): self.assertTrue(any((ROOT/'reports').glob('TEST_REPORT_*.md')))
 def test_installer_no_wait_override(self):
  s=(ROOT/'tools/install_msvc_cmd.bat').read_text(); self.assertNotIn('--wait --add',s); self.assertIn('--add Microsoft.VisualStudio.Workload.VCTools',s)
 def test_cmd_logs(self):
  s=(ROOT/'BUILD_ONLY.bat').read_text();self.assertIn('logs\\build_log.txt',s);self.assertIn('reports\\build_diagnostics_v09497.txt',s)
 def test_no_powershell(self): self.assertNotIn('powershell.exe', (ROOT/'BUILD_ONLY.bat').read_text().lower())
