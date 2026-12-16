from pathlib import Path
r=Path(__file__).resolve().parents[1]
menu=(r/'START_HERE.bat').read_text()
explore=(r/'tools/commands/EXPLORE_CATHEDRAL.bat').read_text()
auto=(r/'tools/commands/TEST_CATHEDRAL.bat').read_text()
assert 'if errorlevel 7 goto EXPLORE' in menu
assert 'if errorlevel 8 goto FASTDEV' in menu
assert 'call "tools\\commands\\EXPLORE_CATHEDRAL.bat"' in menu
assert '--seed 18484' in explore and '--capture' not in explore and '--validate' not in explore
assert '--capture' in auto and 'UPLOAD_TO_CHATGPT.zip' in auto
print('PASS: interactive inspection separate from automated cathedral capture')
