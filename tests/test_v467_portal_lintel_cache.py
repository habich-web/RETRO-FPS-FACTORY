from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "std::vector<signed char> portalLintels" in s
assert "portalLintels.assign(count,-1)" in s
assert "architecturalQueryCache.portalLintels[size_t(idx)]" in s
assert "mayHaveArchitectureSolids(w,nx,ny)" in s
assert "b.z0>=.82 && b.z1>=.90 && b.z1<=1.05 && b.x1>b.x0 && b.y1>b.y0" in s
assert len(re.findall(r"facesActualDoorPortal\(w,x,y,face\)",s))==7
assert "ArchitecturalFrameScope" in s
print("PASS v467 portal classification memoization and original predicate")
