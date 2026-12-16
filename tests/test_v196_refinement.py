from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "v1.96: layered horizontal masonry" in s
assert "RETRO FPS FACTORY 1.196.0" in s
assert "sectorBuildIdentity" in s
print("PASS v1.196 source assertions")
