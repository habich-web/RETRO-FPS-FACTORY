from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'tools/test_msvc_cmd.bat').read_text()
assert '-DCMAKE_BUILD_TYPE=Release' in s
assert '--target test' in s
assert 'BUILD_TESTING=ON' in s
assert 'RETRO FPS FACTORY v2.55.3 - START HERE' in (r/'START_HERE.bat').read_text()
print('PASS: native test suite explicitly uses Release and remains enabled')
