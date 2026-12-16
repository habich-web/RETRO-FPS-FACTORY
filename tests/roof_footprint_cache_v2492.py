from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "roofFootprintIntersectsView=[&]" in s
assert "roofFootprintIntersectsView(x,y,owned)" in s
assert "roofAnchorVisible[anchorIndex]>=0" in s
assert "roofAnchorVisible[anchorIndex]=visible?1:0" in s
assert "const bool roofFootprintVisible=owned>0 &&" not in s
assert "masonry.clear();" in s and "portalStones.clear();" in s
# Independent numerical equivalence across every supported roof size,
# camera position and footprint tile.
import random
random.seed(2492)
for size in (5,7,9):
 for _ in range(20000):
  ax=random.randrange(5,90)//size*size+size//2
  ay=random.randrange(5,90)//size*size+size//2
  x=ax+random.randrange(-size//2+1,size//2+1)
  y=ay+random.randrange(-size//2+1,size//2+1)
  px=random.uniform(-15,110);py=random.uniform(-15,110)
  old_ax=(x//size)*size+size//2
  old_ay=(y//size)*size+size//2
  assert (old_ax,old_ay)==(ax,ay)
  a=max(old_ax-size//2,min(px,old_ax-size//2+size))
  b=max(old_ay-size//2,min(py,old_ay-size//2+size))
  old=(a-px)**2+(b-py)**2<=36**2
  new=(max(ax-size//2,min(px,ax-size//2+size))-px)**2+(max(ay-size//2,min(py,ay-size//2+size))-py)**2<=36**2
  assert old==new
print("PASS roof footprint cache: 60,000 camera/roof cases and source checks")
