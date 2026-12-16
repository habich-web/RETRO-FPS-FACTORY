from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
start=s.index("// v2.287: When ordinary planar ear clipping stalls")
end=s.index("// v2.59.224:",start)
b=s[start:end]
assert "sign*sector::cross" in b
assert "std::isfinite" in b
assert "if(safe)" in b and "ids.clear()" in b
assert "PLANAR_SURFACE_RECOVERED" in b
assert "ab1" in b and "cd1" in b
print("PASS planar convex recovery safeguards")
