from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'RETRO_FPS_FLAT_WALL_PROBE' in s
assert 'if(neutralizeWallTexture || flatWallProbe)glDisable(GL_TEXTURE_2D);' in s
assert s.count('flatWallProbe?.68f:r')==4
assert s.count('flatWallProbe?.68f:g')==4
assert 'glGetTexEnviv(GL_TEXTURE_ENV,GL_COMBINE_RGB,&combineRGB)' in s
assert 'glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE0_RGB,source0RGB)' in s
assert 'glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE1_RGB,source1RGB)' in s
assert 'glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,textureEnv)' in s
print('PASS v2.163 flat wall attribution and fixed-function state containment')
