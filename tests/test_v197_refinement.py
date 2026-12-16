from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "v1.97: dimensional arch returns" in s
assert "RETRO FPS FACTORY 1.197.0" in s
assert "sectorBuildIdentity" in s
print("PASS v1.197 source assertions")
