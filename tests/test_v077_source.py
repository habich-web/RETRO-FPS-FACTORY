from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'Recessed pointed arch' in s
assert 'Structural perimeter fascia' in s
assert 'if(!cathedralAtmosphere){glEnable(GL_FOG)' in s
assert 'litWallVertex(p,ceiling?r.ceil:r.floorAt(p)' in s
assert 'r.kind!=72&&r.kind!=73&&r.walls.size()>=4' in s
print('v0.77 static renderer checks: PASS')
