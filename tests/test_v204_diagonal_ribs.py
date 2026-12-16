from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'stoneDiagonalRib' in s
assert 'std::hypot(dx,dz)' in s
assert 'const double ox=-dz/len*halfWidth' in s
assert 'stoneDiagonalRib(cx+q0x,cy+q0z,cx+q1x,cy+q1z,qh,qh+.027,half)' in s
assert 'stoneBox(cx+std::min(ax,bx)-half' not in s
assert 'if(ix==0 && iz==0)continue' in s
print('PASS oriented lierne geometry')
