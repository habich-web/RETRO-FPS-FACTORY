import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class CompilerBootstrapContract(unittest.TestCase):
 def test_compiler_bootstrap_invoked(self):
  s=(ROOT/'tools/env_windows.bat').read_text()
  self.assertIn('bootstrap_compiler.ps1',s)
  self.assertIn('RFF_GENERATOR=MinGW Makefiles',s)
 def test_verified_download(self):
  s=(ROOT/'tools/bootstrap_compiler.ps1').read_text()
  self.assertIn('Get-FileHash',s)
  self.assertIn('sha256:',s)
  self.assertIn('Refusing unverified download',s)
  self.assertIn('Offline',s)
 def test_build_uses_generator(self):
  s=(ROOT/'tools/build_windows_core.bat').read_text()
  self.assertIn('-G "%RFF_GENERATOR%"',s)
  self.assertIn('if errorlevel 1 goto failed',s)
if __name__=='__main__': unittest.main()
