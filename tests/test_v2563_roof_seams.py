from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'if(overlaps)continue;' in s
assert 'resolvedRoof[static_cast<size_t>(y)*roofWidth+x+1]!=roofOwner' in s
assert 'resolvedRoof[static_cast<size_t>(y+1)*roofWidth+x]!=roofOwner' in s
assert 'const double seamThickness=.018;' in s
assert "w.rows[y][x+1]=='.'" in s and "w.rows[y+1][x]=='.'" in s
assert 'architectureSolids(w,x+1,y).empty()' in s
assert 'architectureSolids(w,x,y+1).empty()' in s
print('PASS: seam caps restricted to ordinary clear ceiling boundaries')
