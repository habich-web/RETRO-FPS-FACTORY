from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/renderer.cpp').read_text()
assert 'const double vaultHalf=4.5;' in s
assert 'const double vaultHalf=4.475;' not in s
assert 'if(b.z0>=.82 && b.z1>=.90 && b.z1<=1.05' in s
assert s.count('if(facesActualDoorPortal(w,x,y,face))continue;')>=6
assert 'if(overlaps)continue;' in s
assert 'if(roofOwner==0 && !outdoor(w,x,y))' in s
print('PASS: chamber perimeter seal, expanded doorway guard, roof ownership retained (source-level only)')
