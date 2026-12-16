from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert s.count('const auto cathedralRoofMeshHeight=')==1
for expr in ('cathedralRoofMeshHeight(a,fixed)','cathedralRoofMeshHeight(b,fixed)','cathedralRoofMeshHeight(fixed,a)','cathedralRoofMeshHeight(fixed,b)'):
 assert expr in s, expr
assert 'return cathedralRoofMeshHeight(axis==0?' in s
assert 'if(tx>=tz)return h00+(h10-h00)*tx+(h11-h10)*tz;' in s
print('PASS shared triangle roof surface')
