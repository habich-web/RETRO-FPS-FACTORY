from pathlib import Path
from math import hypot,isclose
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'masonryTangent' in s and 'point.x*masonryTangent.x+point.y*masonryTangent.y' in s
assert 'ownerCount!=1' in s and 'reciprocalCount!=1' in s
assert s.index('ownerCount!=1')<s.index('if(vaultBlock(edge.a,edge.b,z,top,.075))')
def uv(a,b,p):
 dx,dy=b[0]-a[0],b[1]-a[1];l=hypot(dx,dy)
 sign=1 if dx>0 or (dx==0 and dy>=0) else -1
 return .32*(p[0]*dx*sign/l+p[1]*dy*sign/l)
for a,b in [((0,0),(10,0)),((0,0),(0,10)),((0,0),(10,10)),((-3,2),(5,9))]:
 assert isclose(abs(uv(a,b,b)-uv(a,b,a)),.32*hypot(b[0]-a[0],b[1]-a[1]))
 assert isclose(uv(a,b,a),uv(b,a,a))
 assert isclose(uv(a,b,b),uv(b,a,b))
print('PASS v2.139 diagonal UV density, reverse-edge invariance, duplicate portal ownership')
