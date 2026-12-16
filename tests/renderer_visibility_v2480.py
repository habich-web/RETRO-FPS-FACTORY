from pathlib import Path
import math
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'const double viewForwardX=std::cos(p.yaw);' in s
assert 'const double viewForwardY=std::sin(p.yaw);' in s
assert 'const double cameraForwardDot=dx*viewForwardX+dy*viewForwardY;' in s
assert 'const double distance=std::sqrt(distanceSquared);' in s
assert 'const double distance=std::hypot(double(x)+.5-p.x,double(y)+.5-p.y);' not in s
for a in ('drawArchitecture','drawComposedWall','drawRenaissanceFacade'):
 assert s.count(a+'(w,x,y,combat.profile.palette,shade*sectorLight);')==1
block=s[s.index('// v2.480: These three facade'):s.index('drawCathedralPowerBays(w,x,y,combat.profile.palette,shade*sectorLight);',s.index('// v2.480: These three facade'))]
assert 'if(wallHasExposedFace){' in block
assert all(x in block for x in ('drawArchitecture(', 'drawComposedWall(', 'drawRenaissanceFacade('))
assert 'if(fullWallDetail && wallHasExposedFace)' in s
# Check exact mathematical equivalence of the two distance calculations.
for x in range(-20,21):
 for y in range(-20,21):
  d2=(x+.5-1.75)**2+(y+.5+3.125)**2
  assert math.isclose(math.hypot(x+.5-1.75,y+.5+3.125),math.sqrt(d2),rel_tol=1e-14)
print('PASS renderer visibility, trig hoisting, distance equivalence')
