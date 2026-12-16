from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "constexpr int jointSteps=64;" in s
assert "const int segments=64;" in s
assert "std::abs(zm-linearMid)>.012" in s
assert "if(spring-stationBase>.35)" in s
assert "const sector::V bossX{.19,0},bossY{0,.19};" in s
assert "if(vaultedDoor && apertureTop+.13" in s
assert "if(!safeRay){++roomVaultRejectedRays;continue;}" in s
assert "if(!contained){++roomVaultRejectedStations;continue;}" in s
assert "const double roof0=std::max(vaultBoundaryElevation(r,p0)" in s
print("PASS: v2.60.0 architectural source regression")
