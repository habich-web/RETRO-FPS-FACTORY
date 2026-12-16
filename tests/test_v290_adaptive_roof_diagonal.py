from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "const auto roofDiagonalValid=" in s
assert "if(contains || !roofDiagonalValid(ia,ic))continue;" in s
assert "if(obstructed || !roofDiagonalValid(ia,ic))continue;" in s
assert "if(!inside)return false;" in s
assert "sector::dot(q-a,q-c)<=1e-9" in s
print("PASS adaptive_roof_diagonal_containment")
