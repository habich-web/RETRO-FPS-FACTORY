import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class LauncherContract(unittest.TestCase):
 def test_build_invokes_helper(self):
  s=(ROOT/'build_windows.bat').read_text(); self.assertIn('create_game_launchers.bat',s); self.assertIn('--launch',s)
 def test_discovery_is_scoped(self):
  s=(ROOT/'tools/find_game_executable.ps1').read_text(); self.assertIn("@('dist','build')",s); self.assertIn('retro_fps.exe',s)
 def test_audio_scope(self):
  s=(ROOT/'tools/launch_game.cmd').read_text(); self.assertIn('RETRO_FPS_DISABLE_AUDIO=1',s); self.assertIn('RETRO_FPS_DISABLE_AUDIO=',s)
 def test_shortcuts(self):
  s=(ROOT/'tools/create_game_shortcuts.ps1').read_text(); self.assertIn('Play Retro FPS - No Audio.lnk',s); self.assertIn('Play Retro FPS.lnk',s)
if __name__=='__main__':unittest.main()
