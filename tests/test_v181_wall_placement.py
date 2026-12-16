from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
block=s[s.index("void drawComposedWall("):s.index("// v0.26.0 Architectural Renaissance")]
assert "if(w.solid(nx,ny))continue;" in block
assert "if(zone!=1 && zone!=2)continue;" not in block
assert "zone==0 || zone==3" in block
assert "wallMountedBox(x,y,face,.07,.15" in block
assert "drawComposedWall(w,x,y" in s
print("PASS: composed architectural wall details placed on exposed corridor and threshold faces")
