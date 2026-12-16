import pathlib, unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]
class ToolchainLocation(unittest.TestCase):
    def test_external_cache(self):
        t = (ROOT/'tools/env_windows.bat').read_text()
        self.assertIn('RFF_TOOLCHAIN_ROOT', t)
        self.assertIn('-ToolsDir "%RFF_TOOLCHAIN_ROOT%"', t)
    def test_link_preflight(self):
        self.assertIn('build_probe.cpp', (ROOT/'tools/build_windows_core.bat').read_text())
if __name__ == '__main__': unittest.main()
