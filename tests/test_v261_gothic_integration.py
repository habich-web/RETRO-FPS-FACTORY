from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
for needle in ("constexpr int segments=24;", "glColor3f(.46f,.44f,.40f);", "glColor3f(.48f*shade,.46f*shade,.42f*shade);", "if(spring-base>.38){", "if(!safeRay){++roomVaultRejectedRays;continue;}", "if(!contained){++roomVaultRejectedStations;continue;}", "const double roof0=std::max(vaultBoundaryElevation(r,p0)"):
 assert needle in s,needle
# Later releases may increase sampling; enforce the historical minimum.
match=re.search(r"constexpr int edgeSegments=(\d+);",s)
assert match and int(match.group(1))>=48
print("PASS: v2.61.0 source integration invariants (minimum edge resolution)")
