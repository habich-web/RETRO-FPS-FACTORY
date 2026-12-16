"""Source contract for Gothic canopy bearing bands and relief shading."""
from pathlib import Path

src = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
assert "v(a,za-.16);v(b,zb-.16);v(b,zb-.025);v(a,za-.025);" in src
assert "float(.78+.22*(1.-std::max(std::abs(mx),std::abs(my))))" in src
assert "glBindTexture(GL_TEXTURE_2D,art.basalt); // v2.70" in src
print("PASS: canopy springline below roof, relief shading and stone atlas")
