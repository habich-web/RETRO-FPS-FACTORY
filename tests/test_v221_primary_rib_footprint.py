from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("constexpr int kRibSegments=48")
b=s.index("// v2.204: oriented stone prism",a)
block=s[a:b]
assert "for(int sample=0;sample<=8;++sample)" in block
assert "for(int side=-1;side<=1;++side)" in block
assert "shoulder=fixed+side*halfWidth" in block
assert "h=std::min(h,surface)" in block
assert "if(!validFootprint)continue" in block
assert block.index("const double halfWidth=") < block.index("h=std::min(h,surface)")
print("PASS primary_rib_footprint_clearance")
