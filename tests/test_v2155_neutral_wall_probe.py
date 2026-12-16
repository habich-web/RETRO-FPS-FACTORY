from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'RETRO_FPS_NEUTRAL_WALL_PROBE' in s
assert 'neutralWallProbe && basalt' in s
assert 'if(neutralizeWallTexture)glDisable(GL_TEXTURE_2D);' in s
assert 'if(enabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D);' in s
assert 'const bool basalt=gothicMasonryRoom || mat==6;' in s
print('v2.155 neutral wall isolation PASS')
