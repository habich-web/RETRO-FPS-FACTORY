from pathlib import Path
source=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "static bool sectorOrnamentVisible=true; // F7: room architecture diagnostic" in source
assert "SDLK_F7" in source
assert "if(sectorOrnamentVisible)architecture(r,i,art,sector::len2(r.center-p),game.factorySeed);" in source
assert "RETRO FPS FACTORY 2.54.0" in source
print("PASS: v254 targeted diagnostic")
