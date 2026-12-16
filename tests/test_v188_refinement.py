from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 1.89.0" in s
assert "const double courseHeight=(panelHigh-panelLow)/9.;" in s
assert "inward*.012" in s
assert "roomFacingNormal(r,edge)" in s
print("PASS cathedral refinement")
