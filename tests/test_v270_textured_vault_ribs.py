from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('   // v2.70: keep the cathedral masonry atlas active')
b=s.index('   // v2.07: vault perimeter bearing line',a)
segment=s[a:b]
assert 'glBindTexture(GL_TEXTURE_2D,art.basalt)' in segment
assert 'glTexCoord2d((u+1.)*3.0,(vv+1.)*3.0)' in segment
assert 'glDisable(GL_TEXTURE_2D)' not in segment
print('PASS: canopy structural ribs inherit stone atlas and UVs')
