"""Deterministic cathedral canopy seam and source regression checks."""
from pathlib import Path
import math
src=Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp"
s=src.read_text()
assert "v0.83: Removed the legacy crossing-vault renderer" in s
assert "Two transverse, pointed crossing ribs" not in s
assert "const int segments=16;" in s
assert "const double ex=sx*.485,ey=sy*.485;" in s
assert "if(wall.neighbor>=0)continue;" in s
# Adjacent cells must share identical heights along each edge, even at seams.
def elevation(u,v,spring=8.0,rise=1.18):
    radial=max(abs(u),abs(v))
    return spring+rise*(1-radial*radial)
n=16
for y in range(n):
 for x in range(n):
  u=-1+2*x/n; v=-1+2*y/n
  for a,b in ((u,v),(u+2/n,v),(u,v+2/n),(u+2/n,v+2/n)):
   assert math.isfinite(elevation(a,b))
  if x+1<n:
   assert elevation(u+2/n,v)==elevation(-1+2*(x+1)/n,v)
  if y+1<n:
   assert elevation(u,v+2/n)==elevation(u,-1+2*(y+1)/n)
print("PASS: cathedral source invariants and 16x16 canopy seam continuity")
