from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.115: a narrow limestone bead" in s
assert "curvedVaultRib(impost,center,spring-.075,apex-.075,.028)" in s
assert "curvedVaultRib(stationImpost,center,spring-.075,apex-.075,.026)" in s
assert "if(!safeRay){++roomVaultRejectedRays;continue;}" in s
assert "if(!contained){++roomVaultRejectedStations;continue;}" in s
print("v2.115 rib bead source checks PASS")
