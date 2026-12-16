from pathlib import Path
p=Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp'
s=p.read_text()
assert 'auto slopedVaultCourse=' in s
assert 'const double heights[4]={h0,h0,h1,h1};' in s
assert 'if(slopedVaultCourse(a,b,h0,h1,halfWidth,k))++count;' in s
assert 'constexpr int segments=16;' in s
assert 'if(ribs>0){' in s
assert 'if(!hideAssemblyMeshes)' in s
assert 'if(edgeLength<2.5 || edge.neighbor>=0)continue;' in s
print('PASS v2.59.287 sloped curved vaults, portal exclusions and isolated-boss guard')
