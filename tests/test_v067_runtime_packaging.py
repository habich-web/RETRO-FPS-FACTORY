import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
class RuntimePackaging(unittest.TestCase):
 def test_packaging_invoked(self):
  self.assertIn('package_runtime_windows.bat', (ROOT/'tools/build_windows_core.bat').read_text())
 def test_required_dlls(self):
  t=(ROOT/'tools/package_runtime_windows.bat').read_text()
  for dll in ('libstdc++-6.dll','libgcc_s_seh-1.dll','libwinpthread-1.dll'):
   self.assertIn(dll,t)
  self.assertIn('copy /Y',t)
 def test_missing_dll_is_failure(self):
  self.assertIn('exit /b 1',(ROOT/'tools/package_runtime_windows.bat').read_text())
if __name__=='__main__': unittest.main()
