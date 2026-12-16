from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.51: layered stone spandrels")
b=s.index("// Paired engaged piers",a)
r=s[a:b]
assert "for(int course=0;course<2;++course)" in r
assert "for(int block=0;block<9;++block)" in r
assert "fixtureHash" in r and "stoneColor" in r
assert "architecturalBox" in r and ".775" in r
print("PASS: layered spandrel masonry and cornice source contracts")
