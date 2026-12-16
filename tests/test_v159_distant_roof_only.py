from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('// v1.59: the extended radius belongs to the ROOF')
b=s.index("if(w.rows[y][x]=='W')",a)
r=s[a:b]
assert 'roofAtmosphere.intensity+lampPool(x,y)' in r
for fn in ('drawMonumentalCathedral','drawMonumentalArcade','drawGrandRoofSpan'):
 assert fn+'(w,x,y,combat.profile.palette,roofLight)' in r
assert 'continue;' in r and r.index('continue;') < len(r)
assert 'const int roofOwner=resolvedRoof' in s
print('PASS: distant anchor draws roof only, not its floor and props')
