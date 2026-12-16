from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 1.89.0" in s
assert "const sector::V foot=archFace+along*(side*half);" in s
assert "archShoulder-.25" in s
assert "roomFacingNormal(r,edge)" in s
print("PASS cathedral refinement")
