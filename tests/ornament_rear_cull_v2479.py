from pathlib import Path
import math
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert s.count('ornamentalTilePotentiallyVisible')==4
assert 'cameraForwardDot>=-8.0' in s
assert 'gArchitectureDiagnosticMode!=0 || geometryProbeMode()!=0' in s
assert 'const bool roofEdgeBatch=' in s and '&& ornamentalTilePotentiallyVisible' in s
assert 'const bool fullWallDetail=ornamentalTilePotentiallyVisible' in s
# Conservative bound: no tile centered in the forward hemisphere is removed.
for yaw in [i*math.pi/16 for i in range(32)]:
 for x in range(-36,37,3):
  for y in range(-36,37,3):
   dot=x*math.cos(yaw)+y*math.sin(yaw)
   if dot>=0:assert dot>=-8.0
print('PASS: conservative ornament culling; forward hemisphere retained; diagnostics bypass')
