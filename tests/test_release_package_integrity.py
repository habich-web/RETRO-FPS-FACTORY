"""Executable packaging contract for Windows START_HERE option 1 and generator imports."""
from pathlib import Path
import ast
ROOT=Path(__file__).resolve().parents[1]
NEEDED=["START_HERE.bat","LAUNCH_GAME.bat","tools/commands/BUILD_AND_LAUNCH.bat","tools/commands/BUILD_ONLY.bat","tools/commands/TEST_ALL.bat","tools/build_msvc_cmd.bat","tools/build_timing.py","tools/quality_gate.py","tools/shared_sdl3.py","generator/build_game.py","generator/building_blueprint.py","generator/generate.py","generator/environment_art.py","generator/sprite_art.py","generator/multifloor.py"]
def test_package():
    missing=[p for p in NEEDED if not (ROOT/p).is_file()]
    assert not missing, f"Missing required build/generation files: {missing}"
    for p in NEEDED:
        if p.endswith('.py'):
            ast.parse((ROOT/p).read_text(encoding='utf-8-sig'),filename=p)
    assert 'tools\\build_msvc_cmd.bat' in (ROOT/'tools/commands/BUILD_AND_LAUNCH.bat').read_text()
    assert 'generator\\build_game.py' in (ROOT/'tools/build_msvc_cmd.bat').read_text()
if __name__=='__main__':
    test_package()
    print('PASS: release package required build and generator files present')
