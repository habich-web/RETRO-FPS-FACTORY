from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'engine/src/renderer.cpp').read_text()
def test_portal_emissive_details_untextured():
 b=s.split('void drawDoorPortal(',1)[1].split('void drawWindowSector(',1)[0]
 assert b.index('glDisable(GL_TEXTURE_2D);') < b.index('// v0.51: paired vertical guide lights')
 assert b.index('glDisable(GL_TEXTURE_2D);') > b.index('for(const auto& b:solids)architecturalTexturedBox')
def test_version():
 assert (p/'VERSION.txt').read_text().strip()=='0.52.0'
