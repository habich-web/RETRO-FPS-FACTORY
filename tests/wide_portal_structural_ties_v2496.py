from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawWideRoomTransition(")
b=s.index("void drawDoorPortal(",a)
portal=s[a:b]
assert "structural ceiling-to-portal ties" in portal
assert "for(int side=0;side<2;++side)" in portal
assert "masonryBox(u-.055,.945,depth0-.40,u+.055,.990,depth1+.40)" in portal
assert "masonryBox(depth0-.40,.945,u-.055,depth1+.40,.990,u+.055)" in portal
assert "masonryBox(u-.085,.921,d-.095,u+.085,.953,d+.095)" in portal
assert "masonryBox(d-.095,.921,u-.085,d+.095,.953,u+.085)" in portal
assert portal.index("structural ceiling-to-portal ties") < portal.index("Continuous load-bearing lintel")
assert "if(!masonry.empty())" in portal and "emitArchitecturalTexturedBox" in portal
print("PASS portal structural ties and batched geometry")
