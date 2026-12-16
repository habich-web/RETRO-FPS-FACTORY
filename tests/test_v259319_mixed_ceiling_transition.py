from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double ordinaryCeiling=thisVault?other.ceil:r.ceil;' in s
for v in ('z0','z1','zm'):
    assert f'const double {v}=mixedRoofOwnership ? std::min(ordinaryCeiling,vaultBoundaryElevation(' in s
assert 'sectorVaultSeamsVisible && reciprocal&&!r.outdoor&&!other.outdoor' in s
assert 'const double high=mixedRoofOwnership ? std::max(r.ceil,other.ceil) : sharedCeiling;' in s
assert 'if(wall.neighbor>=0 && int(i)<wall.neighbor)' in s
print('PASS mixed roof/flat upper transition seal source contract')
