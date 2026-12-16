import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class WindowsPathRegression(unittest.TestCase):
 def test_normalized_root_without_trailing_slash(self):
  for file in ("build_windows.bat","tools/create_game_launchers.bat","tools/launch_game.cmd"):
   s=(ROOT/file).read_text()
   self.assertIn('%%~fI',s,file)
 def test_shortcut_script_uses_normalized_root(self):
  s=(ROOT/'tools/create_game_launchers.bat').read_text()
  self.assertIn('"%ROOT%"',s)
  self.assertIn('create_game_shortcuts.ps1',s)
 def test_no_audio_scoped(self):
  s=(ROOT/'tools/launch_game.cmd').read_text()
  self.assertIn('RETRO_FPS_DISABLE_AUDIO=1',s)
if __name__=="__main__":unittest.main()
