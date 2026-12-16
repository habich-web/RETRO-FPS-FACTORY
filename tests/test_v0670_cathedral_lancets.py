from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "r.kind==72 || r.kind==73" in s
assert "if(wall.neighbor>=0)continue;" in s
assert "if(height<6.5)continue;" in s
assert "glEnable(GL_TEXTURE_2D);" in s
print("Cathedral source contract OK")
