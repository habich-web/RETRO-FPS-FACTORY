import pathlib,re,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class WindowsEnvironmentStructure(unittest.TestCase):
 def setUp(self):
  self.s=(ROOT/'tools/env_windows.bat').read_text()
 def test_unique_labels(self):
  labels=re.findall(r'^:([a-z_][a-z_0-9]*)\s*$',self.s,re.I|re.M)
  self.assertEqual(len(labels),len(set(x.lower() for x in labels)))
  self.assertEqual(labels.count('download_cmake'),1)
  self.assertEqual(labels.count('download_compiler'),1)
 def test_no_legacy_failure(self):
  self.assertNotIn('No C++ compiler. Install Visual Studio',self.s)
 def test_dependency_flow(self):
  self.assertIn('call :download_cmake',self.s)
  self.assertIn('call :download_compiler',self.s)
  self.assertIn('bootstrap_cmake.ps1',self.s)
  self.assertIn('bootstrap_compiler.ps1',self.s)
  self.assertIn('RFF_GENERATOR=MinGW Makefiles',self.s)
 def test_no_orphaned_closing_block(self):
  depth=0
  for line in self.s.splitlines():
   t=line.strip()
   if t==')':
    self.assertGreater(depth,0,'orphaned closing parenthesis')
    depth-=1
   elif t.endswith('(') and (t.startswith('if ') or t.startswith('for ')):
    depth+=1
  self.assertEqual(depth,0,'unclosed batch block')
 def test_build_propagates_toolchain(self):
  build=(ROOT/'tools/build_windows_core.bat').read_text()
  self.assertIn('CMAKE_CXX_COMPILER=',build)
  self.assertIn("env_windows.bat",build)
if __name__=='__main__':unittest.main()
