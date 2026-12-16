from pathlib import Path

src = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
assert "if(c1>1e-9&&c2>1e-9&&c3>1e-9)" in src
assert "if(c1>=-1e-9&&c2>=-1e-9&&c3>=-1e-9)" not in src
assert "PLANAR_SURFACE_DEGENERATE" in src
print("PASS v286_planar_floor_triangulation")
