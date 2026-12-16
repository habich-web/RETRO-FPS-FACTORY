from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'set "RETRO_FPS_NEUTRAL_WALL_PROBE=1"' in s
assert 'set "RETRO_FPS_NEUTRAL_WALL_PROBE="' in s
assert 'cathedral_room27_junction_neutral_basalt.bmp 27 35 30' in s
assert 'cathedral_neutral_wall_comparison.py' in s
assert (root/'tools/cathedral_neutral_wall_comparison.py').is_file()
compile((root/'tools/cathedral_neutral_wall_comparison.py').read_text(),'comparison','exec')
assert 'cathedral_neutral_wall_comparison.json' in (root/'tools/cathedral_neutral_wall_comparison.py').read_text()
print('v2.156 automated neutral A/B PASS')
