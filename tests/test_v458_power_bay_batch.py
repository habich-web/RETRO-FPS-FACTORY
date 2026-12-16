from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s.index('void drawCathedralPowerBays(');b=s.index('void drawRenaissanceFacade(',a);c=s[a:b]
assert 'void emitWallMountedBox(' in s
assert c.count('glBegin(GL_QUADS)')==7 and c.count('glEnd();')==7
assert c.count('emitWallMountedBox(')==18
assert c.count('wallMountedBox(')>0  # other single-box draws preserved
assert s.count('void emitArchitecturalTexturedBox(')==1
assert Path(__file__).resolve().parents[1].joinpath('VERSION').read_text().strip()=='2.458.0'
print('PASS seven wall relief batches; 18 source box sites; state boundaries retained')
