from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
def test_cathedral_fog_scoped():
 assert "cathedralAtmosphere" in s and "GL_FOG_START" in s and "GL_FOG_END" in s
 assert "glDisable(GL_FOG);glDisable(GL_DEPTH_TEST)" in s
 assert "w.rooms[atmosphereRoom].kind==72" in s
