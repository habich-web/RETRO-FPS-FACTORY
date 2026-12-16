import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class MSVCSafety(unittest.TestCase):
 def test_entrypoints(self):
  for name in ('BUILD_ONLY.bat','BUILD_AND_LAUNCH.bat','build_windows.bat'):
   self.assertIn('BUILD_ONLY.bat', (ROOT/name).read_text()) if name!='BUILD_ONLY.bat' else self.assertIn('build_msvc.ps1',(ROOT/name).read_text())
 def test_msvc_only(self):
  s=(ROOT/'tools/build_msvc.ps1').read_text()
  self.assertIn('Visual Studio 17 2022',s)
  self.assertIn('Get-FileHash',s)
  self.assertNotIn('bootstrap_compiler',s)
  self.assertIn('build_msvc',s)
 def test_gcc_bootstrap_disabled(self):
  self.assertFalse((ROOT/'tools/bootstrap_compiler.ps1').exists())
  self.assertIn('BUILD_ONLY.bat',(ROOT/'tools/build_windows_core.bat').read_text())
 def test_no_auto_launch(self):
  s=(ROOT/'tools/build_msvc.ps1').read_text()
  self.assertNotIn('Start-Process',s)
  self.assertNotIn('& $exe',s)
 def test_diagnostics(self):
  s=(ROOT/'tools/build_msvc.ps1').read_text()
  self.assertIn('build_diagnostics_v09492.txt',s)
  self.assertIn('build_artifact_sha256.txt',s)
  self.assertIn("$manifest = Join-Path $dist 'build_artifact_sha256.txt'",s)
