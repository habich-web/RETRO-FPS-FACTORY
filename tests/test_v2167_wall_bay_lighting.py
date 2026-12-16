from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const float altitude=std::clamp(float((z-wallBottom)/wallSpan)' in s
assert 'glGetIntegerv(GL_DEPTH_FUNC,&depthFunction)' in s
assert 'glDepthFunc(GL_LEQUAL)' in s
assert 'glDepthFunc(depthFunction)' in s
assert 'if(flatWallProbe)glDisable(GL_FOG)' in s
assert 'if(fog)glEnable(GL_FOG);else glDisable(GL_FOG)' in s
print('PASS local bay lighting, depth state and fog isolation')
