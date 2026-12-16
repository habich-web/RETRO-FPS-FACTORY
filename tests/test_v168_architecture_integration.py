from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "constexpr double kCorbelFinBase=.932;" in r
assert "cx+position-.055,kCorbelFinBase" in r
assert "cx+outward+inward-.06,kCorbelFinBase" in r
assert "cx+position+.055,.973" in r
assert "cx+outward+inward+.06,.973" in r
assert "stoneBox(cx+position-.055,.88" not in r
print("PASS: buttress fin sits on the corbel rather than intersecting all tiers")
