import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
class CacheContract(unittest.TestCase):
    def test_shared_cmake(self):
        s=(ROOT/'tools/env_windows.bat').read_text()
        self.assertIn('RFF_SHARED_CMAKE',s)
        self.assertIn('-ToolsDir "%RFF_SHARED_CMAKE%"',s)
    def test_gcc_reuse(self):
        s=(ROOT/'tools/env_windows.bat').read_text()
        self.assertIn('Reusing shared portable GCC',s)
    def test_incremental(self):
        s=(ROOT/'tools/build_windows_core.bat').read_text()
        self.assertNotIn('rmdir /s /q "build"',s)
if __name__=='__main__': unittest.main()
