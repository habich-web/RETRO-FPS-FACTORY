from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'tools/commands/TEST_CATHEDRAL.bat').read_text()
assert 'set "RC=11"' in s and 'set "RC=12"' in s
assert 'Multiview capture incomplete' in s
print('PASS incomplete capture and pale audit no longer silently succeed')
