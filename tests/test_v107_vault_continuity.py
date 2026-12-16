from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v1.07: bridge the perimeter gap" in s
assert "v1.07: four short corner springer ribs" in s
assert "const double dx=outer?sx*.5:ex,dy=outer?sy*.5:ey;" in s
assert "const double t0=.02+.36*k/8.,t1=.02+.36*(k+1)/8.;" in s
assert "if(roomHasVaultCanopy(r))" in s
print("v1.07 canopy continuity source regression: PASS")
