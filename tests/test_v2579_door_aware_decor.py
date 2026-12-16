from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/renderer.cpp').read_text()
assert 'bool facesActualDoorPortal(' in s
assert 'architectureSolids(w,nx,ny)' in s
assert 'b.z0>=.87 && b.z1>=.98' in s
for fn in ['drawMonumentalRelief','drawComposedWall','drawCathedralPowerBays','drawRenaissanceFacade']:
    start=s.index('void '+fn+'(')
    end=s.find('\nvoid ',start+1)
    block=s[start:end if end>=0 else None]
    assert 'facesActualDoorPortal(w,x,y,face)' in block,fn
assert 'drawDoorPortal(w,x,y);' in s
assert 'drawCathedralPowerBays(w,x,y,' in s
print('PASS: portal-aware wall decoration retains normal cathedral detailing and actual portals')
