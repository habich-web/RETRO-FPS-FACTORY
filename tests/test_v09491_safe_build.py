import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]

class SafeBuildWorkflowTests(unittest.TestCase):
    def test_separate_scripts(self):
        self.assertTrue((ROOT / 'BUILD_ONLY.bat').exists())
        self.assertTrue((ROOT / 'LAUNCH_GAME.bat').exists())
    def test_legacy_launcher_does_not_execute_game(self):
        s = (ROOT / 'BUILD_AND_LAUNCH.bat').read_text().lower()
        self.assertIn('build_only.bat', s)
        self.assertNotIn('launch_game.cmd', s)
    def test_build_windows_does_not_auto_launch(self):
        s = (ROOT / 'build_windows.bat').read_text().lower()
        self.assertNotIn('call "%root%\\tools\\launch_game.cmd" normal', s)
        self.assertIn('verify_build_artifact.ps1', s)
    def test_launch_checks_artifact_and_hash(self):
        s = (ROOT / 'LAUNCH_GAME.bat').read_text().lower()
        self.assertIn('if not exist', s)
        self.assertIn('-verifybeforelaunch', s)
        self.assertIn('if errorlevel 1', s)
    def test_hash_report_is_not_malware_clearance(self):
        s = (ROOT / 'tools' / 'verify_build_artifact.ps1').read_text().lower()
        self.assertIn('get-filehash', s)
        self.assertIn('not a malware scan', s)
        self.assertIn('sha256', s)
        self.assertIn('missing', s)
    def test_original_game_components_remain(self):
        for name in ('engine/src/renderer.cpp', 'generator/build_game.py', 'CMakeLists.txt'):
            self.assertTrue((ROOT / name).exists())

if __name__ == '__main__': unittest.main()
