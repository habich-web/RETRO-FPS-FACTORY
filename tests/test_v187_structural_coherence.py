from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 1.87.0" in s
assert "const sector::V axis=center+along*(side*half);" in s
assert "const double pilasterTop=shoulder;" in s
assert "const double archShoulder=shoulder;" in s and "const double archApex=apex;" in s
assert "const sector::V panelCenter=center+inward*.285;" in s
assert "const sector::V revealBack=center+inward*.295;" in s
assert "no solid triangular void" in s
assert "glColor3f(.025f,.040f,.060f)" not in s
assert "roomFacingNormal(r,edge)" in s
print("PASS v1.87 cathedral structural coherence source checks")
