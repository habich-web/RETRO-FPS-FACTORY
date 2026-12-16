from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert s.index('if errorlevel 1 (echo WARNING: neutral basalt capture unavailable.') < s.index('set "RETRO_FPS_NEUTRAL_WALL_PROBE="')
assert s.index('if errorlevel 1 (echo WARNING: architecture isolation capture unavailable.') < s.index('set "RETRO_FPS_ISOLATE_ARCHITECTURE="')
assert 'if exist "reports\cathedral_visual\cathedral_neutral_wall_comparison.json" del' in s
assert 'cathedral_room27_junction_neutral_basalt cathedral_room27_junction_without_architecture' in s
p=(root/'tools/cathedral_neutral_wall_comparison.py').read_text()
compile(p,'comparison','exec')
for k in ('green_removed_by_neutral_texture_percent','green_appearing_with_neutral_texture_percent','green_persistent_in_both_percent'):assert k in p
print('v2.157 PASS')
