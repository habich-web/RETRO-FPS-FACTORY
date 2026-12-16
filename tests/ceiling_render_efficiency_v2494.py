from pathlib import Path
import math
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert s.count('void emitContinuousCeilingTile(')==1
assert s.count('emitContinuousCeilingTile(w,x,y);')==2
h=s.split('void emitContinuousCeilingTile(',1)[1].split('void drawOwnedRoofBackingTile(',1)[0]
assert h.count('continuousCeilingGridHeight(')==4
assert h.count('texturedVertex(')==6
assert 'std::hypot(double(x)+.5-p.x,double(y)+.5-p.y)' not in s
assert 'std::exp(-float(std::sqrt(distanceSquared))*.16f)' in s
assert 'roofAnchorVisibilityStamp[anchorIndex]==roofVisibilityGeneration' in s
assert 'roofAnchorVisibilityValue[anchorIndex]=visible?1:0' in s
assert 'roofAnchorVisible.assign' not in s
# Mathematical equivalence of both proximity expressions for arbitrary camera/tile centers.
for i in range(10000):
 x=((i*7919)%1021)/13.;y=((i*1543)%997)/11.
 px=((i*97)%443)/7.;py=((i*311)%541)/9.
 d2=(x-px)**2+(y-py)**2
 assert abs(math.exp(-math.hypot(x-px,y-py)*.16)-math.exp(-math.sqrt(d2)*.16))<1e-12
print('PASS ceiling_render_efficiency_v2494: two ceiling paths, four shared samples, stamped roof visibility, 10000 proximity comparisons')
