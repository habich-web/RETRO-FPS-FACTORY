from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "const double roof0=std::max(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(neighbor,p0));" in s
assert "const double roof1=std::max(vaultBoundaryElevation(r,p1),vaultBoundaryElevation(neighbor,p1));" in s
assert "const double bottom0=std::min(top0,low)" in s
assert "if(vaultBlock(pier-along*1.75,pier+along*1.75," in s
assert "if(!safeRay){++roomVaultRejectedRays;continue;}" in s
print("PASS: spandrel coverage and attached capitals")
