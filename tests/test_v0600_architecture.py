from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
assert "v0.60: large continuous transverse vault ribs" in s
assert "if(!outdoor(w,x,y) && w.rows[y][x]=='.')" in s
assert "architecturalBox(x+.43,.79,y+.04,x+.57,.855,y+.96)" in s
print("v0.60 architectural source checks passed")
