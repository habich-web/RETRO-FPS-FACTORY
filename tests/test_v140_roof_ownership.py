"""Compare legacy candidate scanning to aligned anchor selection on synthetic worlds."""
from pathlib import Path
import random
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'const int cx=(x/size)*size+radius;' in s
assert 'const int cy=(y/size)*size+radius;' in s
assert 'if(eligibleRoofAnchor(w,cx,cy,size))return size;' in s
rng=random.Random(140)
for width,height in [(9,9),(10,11),(18,23),(31,37),(64,64)]:
 for iteration in range(30):
  grid=[[rng.random()>.12 for _ in range(width)] for _ in range(height)]
  def eligible(cx,cy,size):
   r=size//2
   return (cx>=r and cy>=r and cx+r<width and cy+r<height and cx%size==r and cy%size==r and all(grid[yy][xx] for yy in range(cy-r,cy+r+1) for xx in range(cx-r,cx+r+1)))
  for y in range(height):
   for x in range(width):
    old=new=0
    for size in (9,7,5):
     r=size//2
     if any(eligible(cx,cy,size) for cy in range(max(r,y-r),min(height-r-1,y+r)+1) for cx in range(max(r,x-r),min(width-r-1,x+r)+1)):
      old=size;break
    for size in (9,7,5):
     r=size//2
     if eligible((x//size)*size+r,(y//size)*size+r,size):
      new=size;break
    assert old==new,(width,height,x,y,old,new)
print('PASS v1.40 roof ownership: 5 dimensions x 30 maps, every tile')
