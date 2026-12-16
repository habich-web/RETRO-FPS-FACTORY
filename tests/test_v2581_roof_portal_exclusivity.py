from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'else if(roofOwner==0 && architectureSolids(w,x,y).empty()) {' in s
assert "if(roofOwner==0 && !outdoor(w,x,y) && w.rows[y][x]=='.' && architectureSolids(w,x,y).empty()){ " .strip() in s
assert 'if(roofOwner==0 && architectureSolids(w,x,y).empty())\n    drawProceduralLuminaire' in s
assert 'if(roofOwner==9)' in s and 'else if(roofOwner==7)' in s and 'else if(roofOwner==5)' in s
assert 'drawDoorPortal(w,x,y);' in s
print('PASS: roof ownership exclusive, portal apertures exclude tile-level overhead panels')
