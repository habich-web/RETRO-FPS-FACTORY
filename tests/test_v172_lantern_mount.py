from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "v1.72: the lantern's old hangers" in r
assert "const double hangerEnd=vaultHeight(u,v)+.006;" in r
assert "cx+.105,vaultHeight(0.,0.)+.008" in r
assert "cx+sign*ringHalf+.045,.772" not in r
print("PASS: lantern hangers and center boss meet shared vault surface")
