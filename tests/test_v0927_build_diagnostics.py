import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class BuildDiagnostics(unittest.TestCase):
 def test_core_build_output(self):
  core=(ROOT/'tools/build_windows_core.bat').read_text()
  self.assertIn('dist\\RetroFPS\\retro_fps.exe',core)
  self.assertIn('ERROR: Expected installed executable',core)
 def test_launcher_fallback_before_detection(self):
  script=(ROOT/'tools/create_game_launchers.bat').read_text()
  self.assertLess(script.index('Play Retro FPS.cmd'),script.index('find_game_executable.ps1'))
  self.assertIn('shortcut_log.txt',script)
 def test_build_logging(self):
  script=(ROOT/'build_windows.bat').read_text()
  for token in ['build_log.txt','shortcut_log.txt','findstr','--launch','create_game_launchers.bat']:
   self.assertIn(token,script)
 def test_discovery(self):
  script=(ROOT/'tools/find_game_executable.ps1').read_text()
  for token in ['dist\\RetroFPS\\retro_fps.exe','build\\Release\\retro_fps.exe','Get-ChildItem']:
   self.assertIn(token,script)
if __name__=='__main__': unittest.main()
