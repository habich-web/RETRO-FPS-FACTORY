from pathlib import Path
s=Path("engine/src/sector_demo.cpp").read_text()
assert "const int slices=vaulted?24:1" in s
assert "vaultBoundaryElevation(r,p0)" in s
assert "RETRO FPS FACTORY 2.55.2" not in s
print("PASS portal-vault header tessellation and runtime identity")
