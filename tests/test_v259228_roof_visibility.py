from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
h=(root/'engine/src/cathedral_geometry.hpp').read_text()
assert 'SINGLE-OWNER VAULT VISIBILITY RECONSTRUCTION' in s
assert 'const int majorBays=' not in s
assert 'closedVaultBeam' not in s
assert 'const int segments=32;' in s
assert 'const double pointed=' in h
assert 'if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
print('Roof ownership, pointed profile, door guards PASS')
