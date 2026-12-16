from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('const sector::V tieMid=(shaft+pier)*.5;')==1
assert s.count('const sector::V tieMid=(shaft+stationPier)*.5;')==1
assert s.count('tieMid-along*.32,tieMid+along*.32')==4
assert s.count('if(shaftPlaced){')>=2
print('PASS primary and intermediate clustered pier ties')
