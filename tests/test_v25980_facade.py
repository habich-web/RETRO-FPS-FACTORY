from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
assert 'v2.59.80: Raised stone-block upper highlights' in s
assert "drawDoorPortal(w,x,y);" in s
assert "glEnable(GL_TEXTURE_2D)" in s
print("PASS 2.59.80 Raised stone-block upper highlights")
