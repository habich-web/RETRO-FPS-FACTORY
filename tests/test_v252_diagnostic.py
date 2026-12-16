from pathlib import Path
source=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "static bool sectorVaultSeamsVisible=true; // F11: shared vault seam diagnostic" in source
assert "SDLK_F11" in source
assert "if(sectorVaultSeamsVisible && reciprocal&&!r.outdoor&&!other.outdoor &&" in source
assert "RETRO FPS FACTORY 2.52.0" in source
print("PASS: v252 targeted diagnostic")
