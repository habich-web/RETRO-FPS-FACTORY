from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'bool roomUsesAdaptiveVault(const sector::Room& r)' in s
assert 'if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;' in s
if '2.34.0' in s or '2.35.0' in s:
 assert 'if(roomUsesAdaptiveVault(r)){' in s
 assert 'ids.erase(ids.begin()+k)' in s
 assert 'vault.elevation(u,vv)' in s
if '2.35.0' in s:
 assert 'std::hypot(b.x-next.x,b.y-next.y)>1e-4' in s
print('Adaptive vault source checks passed')
