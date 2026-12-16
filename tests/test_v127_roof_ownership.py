from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'int dominantRoofFootprint(' in s
assert 'for(int size : {9,7,5})' in s
assert 'if(roofOwner==9){' in s and 'drawMonumentalCathedral(w,x,y,combat.profile.palette,sectorLight);' in s
assert 'else if(roofOwner==7){' in s and 'drawMonumentalArcade(w,x,y,combat.profile.palette,sectorLight);' in s
assert 'else if(roofOwner==5){' in s and 'drawGrandRoofSpan(w,x,y,combat.profile.palette,sectorLight);' in s
assert 'drawVaultedCeiling(w,x,y,combat.profile.palette,sectorLight);' in s
print('PASS: roof ownership and fallback source invariants')
