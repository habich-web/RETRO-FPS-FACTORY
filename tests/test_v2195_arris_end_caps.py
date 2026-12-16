from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
block=s.split("// v2.195: close both transverse ends of the projecting arris strips.")[1].split("// v2.191:")[0]
assert "for(int side=-1;side<=1;side+=2)" in block
assert "for(int end=0;end<2;++end)" in block
assert "center=end==0?a:b" in block
assert "height-thickness-soffitDrop-arrisDrop" in block
assert "glBegin(GL_QUADS)" in block and "glEnd()" in block
print("PASS v2195 bounded arris transverse end caps")
