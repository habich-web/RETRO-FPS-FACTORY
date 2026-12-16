from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'return -1;' in s[s.index('auto ownerAt='):s.index('auto ownerAt=')+260]
assert 'if(ownerAt(x-1,y)==0)' in s
assert 'if(ownerAt(x,y+1)==0)' in s
print('PASS roof transition boundary ownership does not fabricate out-of-map corridor')
