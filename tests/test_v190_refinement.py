from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 1.90.0" in s
assert 'const sector::V borderFace=center+inward*.335;' in s
assert 'if(panelHigh>panelLow+.5)' in s
assert "roomFacingNormal(r,edge)" in s
print("PASS v190 structural refinement")
