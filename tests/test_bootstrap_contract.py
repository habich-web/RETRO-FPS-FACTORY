import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
class BootstrapContract(unittest.TestCase):
    def test_build_invokes_dependency_bootstrap(self):
        build = (ROOT/'tools/build_windows_core.bat').read_text().lower()
        env = (ROOT/'tools/env_windows.bat').read_text().lower()
        self.assertIn('call "tools\\env_windows.bat"', build)
        self.assertIn('call :download_cmake', env)
        self.assertIn('bootstrap_cmake.ps1', env)
        self.assertNotIn('error: cmake missing', build)
    def test_download_uses_checksum(self):
        script = (ROOT/'tools/bootstrap_cmake.ps1').read_text().lower()
        for token in ['get-filehash', 'sha256', 'invoke-webrequest', 'expand-archive', 'rff_verified_sha256']:
            self.assertIn(token, script)
        self.assertLess(script.index('get-filehash'), script.index('expand-archive'))
    def test_offline_guard_and_failure_diagnostics(self):
        ps = (ROOT/'tools/bootstrap_cmake.ps1').read_text().lower()
        env = (ROOT/'tools/env_windows.bat').read_text().lower()
        self.assertIn('if ($offline)', ps)
        self.assertIn('type "%rff_cmake_file%"', env)
        self.assertIn('if errorlevel 1 exit /b 1', env)
    def test_launchers_use_build(self):
        for name in ['smoke_test_windows.bat', 'run_game_windows.bat']:
            self.assertIn('call build_windows.bat', (ROOT/name).read_text().lower())
if __name__ == '__main__': unittest.main()
