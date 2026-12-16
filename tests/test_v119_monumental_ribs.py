from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
assert "constexpr int kRibSegments=24;" in s
assert "normalized*normalized" in s
assert "for(int segment=0;segment<8;++segment)" not in s[s.index("void drawMonumentalCathedral"):s.index("void drawSuspendedGallery")]
print("v1.19 rib static regression PASS")
