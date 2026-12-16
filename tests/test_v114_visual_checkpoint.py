from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class VisualCheckpoint(unittest.TestCase):
 def test_validation_reports_vault_eligibility(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('Cathedral geometry diagnostic: cathedral_rooms=%zu vault_eligible=%zu cathedral_without_vault=%zu',s)
  self.assertIn('if(roomHasVaultCanopy(room))++vaultedRooms',s)
  self.assertIn('if(validateOnly)',s)
 def test_renderer_uses_single_vault_decision(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('if(ceiling&&roomHasVaultCanopy(r))return;',s)
  self.assertIn('if(roomHasVaultCanopy(r)){',s)
 def test_all_launcher_dependencies_present(self):
  for f in ('START_HERE.bat','LAUNCH_GAME.bat','tools/build_msvc_cmd.bat','tools/commands/BUILD_AND_LAUNCH.bat','tools/commands/GENERATE_NEW_GAME.bat','tools/commands/BUILD_ONLY.bat','tools/commands/TEST_ALL.bat','generator/build_game.py','generator/generate.py','generator/multifloor.py','generator/sprite_art.py'):
   with self.subTest(file=f):self.assertTrue((ROOT/f).is_file(),f)
 def test_menu_version(self):
  self.assertIn('v1.14.0',(ROOT/'START_HERE.bat').read_text())
if __name__=='__main__':unittest.main()
