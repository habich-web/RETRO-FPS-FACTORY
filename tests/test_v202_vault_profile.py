from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
for token in ('kRibCrownRelief=.018','crownFactor=std::max(0.,1.-std::abs((a+b)*.5)/kRibReach)','halfWidth=.052+.012*crownFactor','jointInset=std::min(.012,(b-a)*.18)','bossProjection=kRibProjection+kRibCrownRelief'):
 assert token in s, token
print('PASS v2.202 vault profile checks')
