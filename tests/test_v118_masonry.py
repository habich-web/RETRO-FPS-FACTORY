from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "v1.18: staggered masonry courses" in s
assert "elevation(u,vCoord)-.018" in s
assert "elevation(u,vv)-.018" in s
assert "const double shift=(course%2)?.5:0." in s
print("v1.18 masonry source checks passed")
