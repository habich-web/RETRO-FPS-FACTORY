from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "v1.22: layered springer capitals" in s
assert "for(int endpoint=-1;endpoint<=1;endpoint+=2)" in s
assert "architecturalBox(cx+pos-.16,.765" in s
assert "architecturalBox(cx+fixed-.14,.765" in s
assert "never extend into player-height collision space" in s
print("v1.22 static springer checks passed")
