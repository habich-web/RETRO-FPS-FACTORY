from pathlib import Path
r=Path(__file__).resolve().parents[1]
assert (r/'START_HERE.bat').is_file()
assert (r/'tools/commands/TEST_CATHEDRAL.bat').is_file()
assert not (r/'TEST_CATHEDRAL.bat').exists()
assert not list(r.glob('README_v2_*.md'))
assert 'dist\\generated_games' in (r/'tools/commands/GENERATE_NEW_GAME.bat').read_text()
assert 'tools\\cache\\build_msvc_tests' in (r/'tools/test_msvc_cmd.bat').read_text()
assert 'goto CATHEDRAL' in (r/'START_HERE.bat').read_text()
print('Clean root layout passed')
