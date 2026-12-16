from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert 'roofProbeTextureState.begin();' in s
assert 'roofProbeTextureState.restore();' in s
assert 'glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,mode);' in s
assert 'glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE0_RGB,source0RGB);' in s
c=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'RETRO_FPS_FLAT_WALL_PROBE=1' in c
assert 'cathedral_room27_junction_flat_walls.bmp' in c
assert 'cathedral_flat_wall_comparison.py' in c
t=(root/'tools/cathedral_flat_wall_comparison.py').read_text()
assert 'cathedral_flat_wall_comparison.json' in t
print('PASS roof probe state restoration and automatic flat wall capture')
