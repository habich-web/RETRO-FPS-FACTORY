from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(r.walls.size()<4)return false;' in s
assert 'std::abs(std::abs(twiceArea)*.5-boxArea)>boxArea*1e-5' in s
assert 'if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;' in s
assert 'if(roomHasVaultCanopy(r)){' in s
assert 'const double ex=sx*.5,ey=sy*.5;' in s
if '2.31.0' in s or '2.32.0' in s:
 assert 'std::abs(b.x-next.x)>tolerance' in s
if '2.32.0' in s:
 assert 'std::hypot(a.x-b.x,a.y-b.y)<tolerance' in s
print('Vault ownership static checks passed')
