from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'engine/src/renderer.cpp').read_text()
def test_jamb_lights_are_portal_local():
 block=s.split('void drawDoorPortal(',1)[1].split('void drawWindowSector(',1)[0]
 assert 'const auto solids=architectureSolids(w,x,y)' in block
 assert 'if(b.z0>.04 || b.z1<.80 || b.z1>.90)continue;' in block
 assert 'sx<.11 && sy>.20 && sy<.30' in block
 assert 'sy<.11 && sx>.20 && sx<.30' in block
 assert 'architecturalBox(cx-.005,.19,cy-.010,cx+.005,.69,cy+.010)' in block
 assert 'architecturalBox(cx-.010,.19,cy-.005,cx+.010,.69,cy+.005)' in block
def test_version():
 assert (p/'VERSION.txt').read_text().strip()=='0.51.0'
