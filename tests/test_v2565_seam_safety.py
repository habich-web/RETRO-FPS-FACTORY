from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "if(roofOwner>0 && !outdoor(w,x,y) && !w.solid(x,y))" in s
assert "!outdoor(w,x+1,y) && !w.solid(x+1,y)" in s
assert "!outdoor(w,x,y+1) && !w.solid(x,y+1)" in s
print("PASS ceiling seam safety guards")
