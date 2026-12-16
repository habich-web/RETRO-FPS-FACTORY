from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 1.92.0" in s
assert "// v1.92: the shaft's base and capital" in s
assert 'const sector::V rear=axis+inward*.17;' in s
assert "roomFacingNormal(r,edge)" in s
print("PASS v192 structural refinement")
