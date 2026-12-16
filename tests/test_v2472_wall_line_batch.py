from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
a=s.index('   // v2.472: one immediate-mode line batch')
b=s.index('   // v2.59.81: Deep pilaster vertical silhouette.',a)
section=s[a:b]
assert section.count('glBegin(GL_LINES);')==1
assert section.count('glEnd();')==1
assert section.count('glColor3f(')==5
assert section.count('vertex(')==40
assert 'glLineWidth' not in section
assert 'glBindTexture' not in section
assert 'glDisable' not in section
print('PASS five_wall_masonry_passes_batched')
