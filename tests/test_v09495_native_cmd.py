import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class NativeCmdBuild(unittest.TestCase):
 def test_no_powershell_in_entrypoints(self):
  for name in ['BUILD_ONLY.bat','LAUNCH_GAME.bat','tools/build_msvc_cmd.bat','tools/install_msvc_cmd.bat']:
   data=(ROOT/name).read_text().lower()
   self.assertNotIn('powershell.exe',data,name)
   self.assertNotIn('executionpolicy bypass',data,name)
 def test_build_logs_before_call(self):
  data=(ROOT/'BUILD_ONLY.bat').read_text()
  self.assertLess(data.index('>"%LOG%"'),data.index('call "%ROOT%\\tools\\build_msvc_cmd.bat"'))
  self.assertIn('pause >nul',data)
 def test_build_no_launch(self):
  data=(ROOT/'tools/build_msvc_cmd.bat').read_text().lower()
  self.assertNotIn('start "',data)
  self.assertIn('cmake',data)
  self.assertIn('vswhere',data)
 def test_install_requires_consent(self):
  data=(ROOT/'tools/install_msvc_cmd.bat').read_text()
  self.assertIn('set /p "CONSENT=',data)
  self.assertIn('Microsoft.VisualStudio.2022.BuildTools',data)
  self.assertIn('Microsoft.VisualStudio.Workload.VCTools',data)
 def test_launch_requires_hash_and_consent(self):
  data=(ROOT/'LAUNCH_GAME.bat').read_text()
  self.assertIn('certutil -hashfile',data)
  self.assertIn('set /p "CONSENT=',data)
 def test_preserve_source(self):
  prior=pathlib.Path('/mnt/data/work9494/fps092')
  if prior.exists():
   for path in (prior/'engine').rglob('*'):
    if path.is_file(): self.assertEqual(path.read_bytes(),(ROOT/path.relative_to(prior)).read_bytes())
