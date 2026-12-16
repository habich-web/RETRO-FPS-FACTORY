from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 1.91.0" in s
assert 'const int facets=7;' in s
assert '// v1.91: a second inset voussoir band' in s
assert "roomFacingNormal(r,edge)" in s
print("PASS v191 structural refinement")
