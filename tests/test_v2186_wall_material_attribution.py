from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
b=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'RETRO_FPS_WALL_MATERIAL_PROBE' in s
assert 'materialProbe==1 && metal' in s
assert 'materialProbe==2 && !basalt && !metal' in s
assert 'neutralizeWallTexture || flatWallProbe || isolateMaterial' in s
assert 'cathedral_room27_junction_without_%%M_atlas.bmp' in b
assert 'for %%M in (metal ordinary)' in b
print('PASS v2186_wall_material_attribution')
