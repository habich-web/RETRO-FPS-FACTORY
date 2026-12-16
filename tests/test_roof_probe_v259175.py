from pathlib import Path

def test_roof_probe_material_bypass():
 s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
 assert "GL_SOURCE0_RGB,GL_PRIMARY_COLOR" in s
 assert "GL_COMBINE_RGB,GL_REPLACE" in s
 assert "GL_TEXTURE_ENV_MODE,GL_MODULATE" in s
 assert "beginRoofProbe();probeRoofColor=true;surface(r,true,art)" in s
 assert "beginRoofProbe();probeRoofColor=true;architecture(" in s
 assert "endRoofProbe(fogOn,alphaOn)" in s
