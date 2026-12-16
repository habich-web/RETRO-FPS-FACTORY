from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s.index(' if(w.upperFloor.present()){',s.index('void renderScene('))
b=s.index(' // v1.57: resolve roof ownership',a)
section=s[a:b]
assert section.count('glBegin(GL_QUADS)')==1
assert section.count('glEnd();')==1
assert section.count('glDisable(GL_TEXTURE_2D)')==1
assert section.count('vertex(')==24
assert 'if(exposed)' in section
assert 'MultiFloor::stair(tile)' in section
print('PASS upper_deck_single_batch_and_geometry')
