from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for x in ['roomVaultPortalCornerAccents','portal_corner_accents=%u','passageHeight>=2.8','span>=2.2','std::min({.24,span*.045,span*.08})','vaultBlock(edge.a,edge.a+axis*cornerWidth,low,high,.045)','vaultBlock(edge.b-axis*cornerWidth,edge.b,low,high,.045)','if(!hasLintel){']:
 assert x in s,x
assert 'if(!hasLintel){++roomVaultPortalFullHeight;continue;}' not in s
print('PASS v2.161 full-height Gothic portal corner accents')
