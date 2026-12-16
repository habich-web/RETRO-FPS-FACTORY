from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const int majorBays=4, detailSteps=48;' in s
assert 'for(int side=0;side<(bay==majorBays-1?2:1);++side)' in s
assert 'for(int boss=1;boss<=3;boss+=2)' in s
assert 'cathedral_floor_skirting_221' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
assert 'if(!ceiling && !r.outdoor && (r.kind==72 || r.kind==73))' in s
assert 'if(wall.neighbor>=0)continue;' in s
assert 'roomFacingNormal(const sector::Room& room,sector::V edge);' in s
assert (Path(__file__).resolve().parents[1]/'VERSION').read_text().strip()=='2.59.227'
print('PASS: 4-bay cathedral vault, single-owner ribs, floor and skirting source contracts')
