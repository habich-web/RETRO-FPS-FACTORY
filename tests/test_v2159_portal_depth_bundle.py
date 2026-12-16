from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for token in ['const double portalTop=std::max(wall.lintel, reciprocalIt->lintel);','const double seamLowerBound=std::max(seamFloor,protectedOpeningTop);','if(seamLowerBound>=high-.015)return;','std::clamp(zLeft,seamLowerBound,high)','if(wall.lintel>0 && upper+.12<std::min(r.ceil,n.ceil)','glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite)','glDepthMask(GL_TRUE)','glDepthMask(depthWrite)','rejected_disconnected_boss_candidates=%u']:
 assert token in s,token
assert 'disconnected_bosses=%u' not in s
print('PASS v2.159 portal, depth, and diagnostic regressions')
