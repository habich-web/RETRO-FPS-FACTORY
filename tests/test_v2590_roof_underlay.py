from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/renderer.cpp').read_text()
assert 'if(roofOwner>0 && !outdoor(w,x,y))' in s
assert 'void drawOwnedRoofBackingTile(' in s
assert s.count('drawOwnedRoofBackingTile(w,x,y,') == 2
assert 'texturedVertex(x,h01,y+1,0,1);' in s
assert 'texturedVertex(x+1,h10,y,1,0);' in s
assert 'const double h11=backingHeight(x+1,y+1);' in s
assert 'architecturalBox(x+.978,seamY' not in s
assert 'architecturalBox(x,seamY' not in s
assert 'if(roofOwner==0 && !outdoor(w,x,y))' in s
assert 'if(roofOwner==9){if(x%9==4 && y%9==4)' in s
assert 'drawDoorPortal(w,x,y);' in s
print('PASS: textured roof backing, no floating seam boxes, roofs and portals preserved')
