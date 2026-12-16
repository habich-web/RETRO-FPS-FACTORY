from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[1]
class LauncherStabilization(unittest.TestCase):
    def test_launcher_present(self):
        self.assertTrue((ROOT / "START_HERE.bat").is_file())
    def test_menu_routes_exist(self):
        text=(ROOT / "START_HERE.bat").read_text()
        for name in ("BUILD_AND_LAUNCH.bat", "GENERATE_NEW_GAME.bat", "BUILD_ONLY.bat", "LAUNCH_GAME.bat", "TEST_ALL.bat"):
            self.assertIn(name, text)
            self.assertTrue((ROOT / name).exists())
    def test_menu_error_reporting(self):
        text=(ROOT / "START_HERE.bat").read_text()
        self.assertIn("%ERRORLEVEL%",text)
        self.assertIn("Action failed",text)
    def test_build_diagnostic_directories(self):
        text=(ROOT / "tools/build_msvc_cmd.bat").read_text()
        self.assertIn('if not exist "%ROOT%\\reports" mkdir "%ROOT%\\reports"',text)
        self.assertIn('if not exist "%ROOT%\\logs" mkdir "%ROOT%\\logs"',text)
if __name__ == "__main__": unittest.main()
