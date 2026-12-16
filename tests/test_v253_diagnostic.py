from pathlib import Path
source=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "static bool sectorPortalHeadersVisible=true; // F12: upper portal masonry diagnostic" in source
assert "SDLK_F12" in source
assert "if(sectorPortalHeadersVisible && upper<r.ceil-1e-5)wallQuad(a,b,std::max(upper,fa),std::max(upper,fb),r.ceil,r.ceil,wall.material,art);" in source
assert "RETRO FPS FACTORY 2.53.0" in source
print("PASS: v253 targeted diagnostic")
