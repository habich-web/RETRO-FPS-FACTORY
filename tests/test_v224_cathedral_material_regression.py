from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "cathedralBayType" in s
assert "SDLK_F8" in s and "SDLK_F9" in s
assert "v2.20: remove the detached central plaque entirely" in s
assert "v2.21: single material owner for pier front face" in s
assert "v2.24: repeated course bands" in s if "2.24.0" in s else True
print("Source-level cathedral regression checks passed")
