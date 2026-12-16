from pathlib import Path
import re
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
a=s.index("if(elevationTile=='r'||elevationTile=='R'||elevationTile=='s'||elevationTile=='S'||elevationTile=='C'){")
b=s.index("glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);",a)
block=s[a:b]
assert block.count("glBegin(GL_QUADS)")==1
assert block.count("glEnd();")==1
assert block.index("glBegin(GL_QUADS)")<block.index("auto edge=[&]")<block.index("glEnd();")
assert block.count("edge(x")==4
assert "constexpr int parts=12" in block
assert "texturedVertex(x0,neighbor,y0,t0,0)" in block
assert "texturedVertex(x1,std::max(neighbor,h1),y1,t1,h1)" in block
print("PASS elevation skirts share one batch while preserving 12 samples and four sides")
