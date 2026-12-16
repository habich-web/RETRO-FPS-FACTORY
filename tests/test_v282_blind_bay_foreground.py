from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.282: this foreground backing is drawn AFTER' in s
assert 'glColor3f(.19f,.23f,.26f);' in s
assert 'const sector::V blindFace=face-inward*.014;' in s
assert 'for(int course=1;course<8;++course)' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
print('PASS v282_foreground_masonry')
