from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
start=s.index('struct WallTextureState {',s.index('void wallQuad('))
end=s.index('} wallTextureState;',start)
body=s[start:end]
for token in ('glGetTexEnviv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&textureEnv)', 'glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE)', 'glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,textureEnv)', 'glDisable(GL_BLEND)', 'glDisable(GL_ALPHA_TEST)', 'if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND)', 'if(alphaTest)glEnable(GL_ALPHA_TEST);else glDisable(GL_ALPHA_TEST)', 'glColor4fv(color)'):
 assert token in body, token
assert body.index('glDisable(GL_BLEND)') < body.index('~WallTextureState()')
assert body.index('glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,textureEnv)') > body.index('~WallTextureState()')
print('PASS v2.158 opaque wall GL state scope')
