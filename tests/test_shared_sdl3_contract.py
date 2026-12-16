import pathlib, unittest
R=pathlib.Path(__file__).resolve().parents[1]
class SharedSDL3Contract(unittest.TestCase):
 def test_build_uses_shared_prefix(self):
  s=(R/'tools/build_msvc_cmd.bat').read_text()
  self.assertIn('shared_sdl3.py',s)
  self.assertIn('-DRFF_FETCH_SDL3=OFF',s)
  self.assertIn('-DRFF_SDL3_PREFIX=',s)
 def test_versioned_cache_is_toolchain_scoped(self):
  s=(R/'tools/shared_sdl3.py').read_text()
  self.assertIn('toolchain',s)
  self.assertIn('SDL3Config.cmake',s)
  self.assertIn('SDL3.dll',s)
  self.assertIn('SDL3.lib',s)
 def test_sdl_install_is_enabled_in_bootstrap_and_config(self):
  s=(R/'tools/shared_sdl3.py').read_text()
  self.assertIn('set(SDL_INSTALL ON CACHE BOOL',s)
  self.assertIn("'-DSDL_INSTALL=ON'",s)
 def test_full_test_gate_still_called(self):
  self.assertIn('TEST_ALL.bat',(R/'tools/commands/BUILD_ONLY.bat').read_text())
if __name__=='__main__':unittest.main()
