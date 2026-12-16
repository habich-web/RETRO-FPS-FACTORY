from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
a=s.index('if(roomUsesAdaptiveVault(r) &&')
b=s.index('if(roomHasVaultCanopy(r) &&',a)
section=s[a:b]
assert 'const double edge=std::min(1.,std::max(std::abs(u),std::abs(w)));' in section
assert 'glColor3f(shade*.94f,shade*.90f,shade*.84f);' in section
assert 'glTexCoord2d(p.x*.55,p.y*.55);v(p,zAt(p));' in section
assert 'glBindTexture(GL_TEXTURE_2D,art.basalt)' in section
print('PASS: continuous adaptive-vault relief shading')
