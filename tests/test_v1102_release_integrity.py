from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class ReleaseIntegrity(unittest.TestCase):
    def test_required_build_scripts(self):
        for name in ('START_HERE.bat','tools/build_msvc_cmd.bat','tools/artifact_hash.py','generator/build_game.py','generator/generate.py','generator/multifloor.py','generator/sprite_art.py','tools/commands/BUILD_AND_LAUNCH.bat','tools/commands/BUILD_ONLY.bat'):
            with self.subTest(name=name): self.assertTrue((ROOT/name).is_file(),name)
    def test_build_script_generator_contract(self):
        s=(ROOT/'tools/build_msvc_cmd.bat').read_text()
        self.assertIn('generator\\build_game.py',s)
        self.assertIn('if not exist "%ROOT%\\generator\\build_game.py"',s)
    def test_python_generator_compiles(self):
        import py_compile
        for name in ('generator/build_game.py','generator/generate.py','generator/multifloor.py','generator/sprite_art.py'):
            with self.subTest(name=name): py_compile.compile(str(ROOT/name),doraise=True)
if __name__=='__main__':unittest.main()
