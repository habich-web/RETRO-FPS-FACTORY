import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class V057Regression(unittest.TestCase):
 def test_compiler_atomic_rename_and_rollback(self):
  s=(ROOT/'tools/bootstrap_compiler.ps1').read_text()
  self.assertIn("Rename-Item -LiteralPath $stage -NewName 'winlibs'",s)
  self.assertIn("Rename-Item -LiteralPath $backup -NewName 'winlibs'",s)
  self.assertNotIn('Move-Item -Path $stage -Destination $install',s)
 def test_mouse_and_minimized_window(self):
  s=(ROOT/'engine/src/main.cpp').read_text()
  for token in ['SDL_SetWindowMouseGrab(win,on)','SDL_GetWindowRelativeMouseMode(win)','SDL_EVENT_WINDOW_FOCUS_GAINED','if(width>0&&height>0)']:
   self.assertIn(token,s)
if __name__=='__main__':unittest.main()
