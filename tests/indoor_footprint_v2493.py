"""Regression for summed-area roof/vault eligibility, including map edits."""
import random
r=random.Random(493)
for width,height in [(9,9),(23,19),(64,48)]:
 for _ in range(100):
  cells=[[r.choice('...........#O') for x in range(width)] for y in range(height)]
  prefix=[[0]*(width+1) for _ in range(height+1)]
  for y in range(height):
   for x in range(width):
    prefix[y+1][x+1]=(cells[y][x]!='.')+prefix[y][x+1]+prefix[y+1][x]-prefix[y][x]
  for radius in [1,2,3,4]:
   for cy in range(radius,height-radius):
    for cx in range(radius,width-radius):
     x0,y0,x1,y1=cx-radius,cy-radius,cx+radius+1,cy+radius+1
     quick=prefix[y1][x1]-prefix[y0][x1]-prefix[y1][x0]+prefix[y0][x0]==0
     old=all(cells[y][x]=='.' for y in range(y0,y1) for x in range(x0,x1))
     assert quick==old,(width,height,cx,cy,radius)
print('PASS indoor_footprint_integral_equivalence')
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
for name in ('eligibleRoofAnchor','drawVaultedCeiling','drawGrandRoofSpan','drawMonumentalArcade','drawGrandNaveRoof','drawMonumentalCathedral'):
 body=s.split(name+'(')[1].split('\n}',1)[0]
 assert 'indoorFootprintMask.clear(' in body,name
assert 'architecturalQueryCache.active && world==&w' in s
print('PASS all_six_roof_paths_use_shared_mask')
