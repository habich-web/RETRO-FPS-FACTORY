from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "const auto windowLitStone=" in r
assert "stoneColor(shade);" in r and "setBoxTint(stoneR*(1.f-k)" in r
assert "std::clamp(strength,0.f,.35f)" in r
w=r[r.index("// v1.47: coordinated Gothic clerestory"):r.index("// v1.49: relocate arcade crowns")]
assert w.count("windowLitStone(")==4
assert "windowLitStone(.22f*brightness,amber,.12f)" in w
assert "windowLitStone(.73f*brightness,amber,.19f)" in w
assert "windowLitStone(.69f*brightness,amber,.28f)" in w
assert "if(amber)setBoxTint(" in w
print("PASS: amber/cyan localized tint on recess, tracery and sill")
