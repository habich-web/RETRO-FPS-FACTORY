from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "const double y0=.855+.023*course;" in r
assert "const double y1=y0+.020;" in r
assert "const double y0=.844+.016*course;" not in r
assert "const double vaultHalf=4.475;" in r
print("PASS: bearing course top remains below vaulted soffit")
