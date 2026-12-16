from pathlib import Path
import ast
r=Path(__file__).resolve().parents[1]
script=(r/'tools/autonomous_developer.py').read_text()
ast.parse(script)
menu=(r/'START_HERE.bat').read_text()
assert 'choice /C 1234567890ABCD' in menu
assert 'if errorlevel 14 goto AUTODEV' in menu
assert 'call "tools\\commands\\AUTONOMOUS_DEVELOPMENT.bat"' in menu
assert (r/'tools/commands/AUTONOMOUS_DEVELOPMENT.bat').exists()
assert (r/'tools/commands/STOP_AUTONOMOUS_DEVELOPMENT.bat').exists()
assert 'git(' in script and 'rollback()' in script
assert 'build_msvc_cmd.bat' in script and 'FAST_DEV.bat' in script
assert 'codex' in script and "'--sandbox', 'workspace-write'" in script and "'--full-auto'," not in script
assert 'CAPTURE_AND_SEND.bat' in (r/'docs/AUTONOMOUS_DEVELOPMENT.md').read_text()
assert (r/'VERSION').read_text().strip() == '2.509.0'
print('PASS autonomous_development_v2502')
