from pathlib import Path
root=Path(__file__).resolve().parents[1]
build=(root/'tools/build_msvc_cmd.bat').read_text()
test=(root/'tools/test_msvc_cmd.bat').read_text()
assert '-DBUILD_TESTING=ON' in build
assert '-DBUILD_TESTING=OFF' not in build
assert 'build_msvc_nmake' in test
assert 'build_msvc_tests_ninja' not in test
assert '--target test' in test
assert '--parallel' in test
assert 'SDL3' in test
print('PASS: unified native build retains all registered CTest checks')
