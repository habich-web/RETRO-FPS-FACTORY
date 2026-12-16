from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class LauncherPackageTests(unittest.TestCase):
 def test_builder_exists(self):
  self.assertTrue((ROOT/'tools/build_msvc_cmd.bat').is_file())
 def test_builder_uses_msvc(self):
  s=(ROOT/'tools/build_msvc_cmd.bat').read_text().lower()
  for marker in ('vswhere','vcvars64.bat','cmake','--build','--install'):
   self.assertIn(marker,s)
 def test_menu_version(self):
  self.assertIn('v1.10.1',(ROOT/'START_HERE.bat').read_text())
 def test_menu_targets_exist(self):
  s=(ROOT/'START_HERE.bat').read_text()
  for name in ('BUILD_AND_LAUNCH.bat','BUILD_ONLY.bat','GENERATE_NEW_GAME.bat','TEST_ALL.bat'):
   self.assertIn(name,s)
   self.assertTrue((ROOT/'tools/commands'/name).is_file())
 def test_build_commands_have_preflight(self):
  for name in ('BUILD_AND_LAUNCH.bat','BUILD_ONLY.bat'):
   s=(ROOT/'tools/commands'/name).read_text()
   self.assertIn('if not exist "tools\\build_msvc_cmd.bat"',s)
   self.assertIn('call "tools\\build_msvc_cmd.bat"',s)
if __name__=='__main__': unittest.main()
