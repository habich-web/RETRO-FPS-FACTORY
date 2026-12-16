from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v2.223: use the same bilinear surface")
b=s.index("h-=kRibInset;",a)
r=s[a:b]
for phrase in ("sample<=8", "side=-1;side<=1", "std::isfinite(surface)", "validFootprint=false", "if(!validFootprint || !std::isfinite(h))continue", "h=std::min(h,surface)"):
 assert phrase in r,phrase
print("PASS primary_rib_validity")
