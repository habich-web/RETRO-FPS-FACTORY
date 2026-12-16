from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'engine/src/renderer.cpp').read_text()
def test_shared_portal_geometry():
 b=s.split('void drawDoorPortal(',1)[1].split('void drawWindowSector(',1)[0]
 assert 'architectureSolids(w,x,y)' in b
 assert 'for(const auto& b:solids)architecturalTexturedBox' in b
 assert 'if(b.z0 < .85 || b.z1 < .95)continue' in b
 assert 'glDisable(GL_TEXTURE_2D);' in b
 assert 'architecturalBox(' in b

def test_version():
 assert (p/'VERSION.txt').read_text().strip()in ('0.50.0','0.51.0')
