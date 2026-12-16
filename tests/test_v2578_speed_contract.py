from pathlib import Path
root=Path(__file__).resolve().parents[1]
native=(root/'tools/test_msvc_cmd.bat').read_text()
assert 'RFF_FETCH_SDL3=OFF' in native
assert 'RFF_SDL3_PREFIX=' in native
assert '-G Ninja' in native
assert '--parallel' in native
assert '--target test' in native
assert 'if errorlevel 1 exit /b 22' in native
assert 'SDL3.dll' in native and 'SDL3.lib' in native
timing=(root/'tools/build_timing.py').read_text()
assert "'BLOCKED' if a.exit_code==2" in timing
quality=(root/'tools/quality_gate.py').read_text()
assert 'check_timings_seconds' in quality
assert 'native_cpp_regression_suite' in quality
print('PASS: shared SDK native regression, parallel build, timing and visual blocker contract')
