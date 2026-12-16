"""Conservative visibility traversal: compare new row bounds with legacy square."""
from pathlib import Path
import math,random
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'kMaxRoofBackingReach=visibleRadius+9.0*1.4142135623730951' in s
assert 'rowMinX=std::max(drawMinX,int(std::ceil(p.x-.5-maxXOffset)))' in s
assert 'rowMaxX=std::min(drawMaxX,int(std::floor(p.x-.5+maxXOffset))+1)' in s
assert 'end conservative circular row traversal' in s
rng=random.Random(475)
checked=0
for _ in range(100):
 px=rng.uniform(10,120);py=rng.uniform(10,120)
 maxreach=36+9*math.sqrt(2)
 for y in range(math.floor(py)-55,math.floor(py)+56):
  dy=y+.5-py
  if dy*dy>maxreach*maxreach:continue
  bound=math.sqrt(maxreach*maxreach-dy*dy)
  xmin=math.ceil(px-.5-bound);xmax=math.floor(px-.5+bound)+1
  for x in range(math.floor(px)-55,math.floor(px)+56):
   dx=x+.5-px
   if dx*dx+dy*dy<=maxreach*maxreach+1e-9:
    assert xmin<=x<xmax,(px,py,x,y,xmin,xmax)
    checked+=1
assert checked>600000
print('PASS: conservative row bounds preserve',checked,'candidate tiles')
