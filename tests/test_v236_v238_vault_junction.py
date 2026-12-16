from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'vaultBoundaryElevation(const sector::Room& r,sector::V pt)' in s
assert 'int(i)<wall.neighbor' in s
assert 'wallQuad(p0,p1,bottom0,bottom1,high,high,1,art)' in s
assert 'roomHasVaultCanopy(other)||roomUsesAdaptiveVault(other)' in s
assert 'if(isDoor)' in s
assert 'if(reciprocal&&!r.outdoor&&!other.outdoor &&' in s
print('Vault junction source checks passed')
