from pathlib import Path
r=Path(__file__).resolve().parents[1]
build=(r/'tools/commands/BUILD_AND_LAUNCH.bat').read_text()
only=(r/'tools/commands/BUILD_ONLY.bat').read_text()
alltests=(r/'tools/commands/TEST_ALL.bat').read_text()
gate=(r/'tools/quality_gate.py').read_text()
assert 'call "tools\\build_msvc_cmd.bat" > "logs\\build_log.txt" 2>&1' not in build
assert '[1/3] Starting MSVC build' in build
assert '[2/3] Build succeeded' in build
assert 'print(f\'{status:8} {name}\', flush=True)' in gate
assert 'python -u tools\\quality_gate.py' in alltests
assert 'RETRO FPS FACTORY v2.55.3 - START HERE' in (r/'START_HERE.bat').read_text()
print('PASS: visible build/test progress contracts')
