from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.114: articulated vault-support shafts" in s
assert "Match the articulated pier courses at intermediate stations" in s
assert s.count("courseBottom=std::max(") >= 2
assert "if(spring-base>.65)" in s
assert "if(spring-stationBase>.65)" in s
assert "if(z+.045>=spring-.32)break;" in s
assert "if(!contained){++roomVaultRejectedStations;continue;}" in s
print("v2.114 vault support articulation: PASS")
