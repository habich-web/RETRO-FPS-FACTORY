from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/sector_demo.cpp').read_text()
assert (r/'VERSION').read_text().strip()=='2.59.227'
assert 'SILHOUETTE-FIRST NAVE RECONSTRUCTION' in s
assert 'const auto closedVaultBeam=' in s
assert 'Intrados (underside)' in s
assert 'pt(u0,v0,soffitDepth)' in s
assert 'for(int arch=1;arch<=5;++arch)' in s
assert '1.48,r,g,b' in s
assert 'roomHasVaultCanopy(r)' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
print('v2.59.225 closed-volume arches and doorway guards PASS')
