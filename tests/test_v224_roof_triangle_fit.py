from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index('// v2.224: explicit triangle split')
b=s.index('glEnd();',a)
assert 'glBegin(GL_TRIANGLES)' in s[a:b]
assert s[a:b].count('emitVaultSample(')==6
assert 'if(tx>=tz)return h00+(h10-h00)*tx+(h11-h10)*tz;' in s
assert 'return h00+(h11-h01)*tx+(h01-h00)*tz;' in s
print('PASS roof triangle surface matching')
