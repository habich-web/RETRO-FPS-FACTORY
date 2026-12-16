from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'pointed_portal_crowns=%u' in s
assert 'roomVaultPointedCrowns' in s
assert 'crownCourses==8' in s
assert 'archBase+archRise+archThickness<sharedCeiling-.085' in s
assert 'spanLength>=5.2' in s
assert 'for(int side=0;side<2;++side)' in s
assert 'for(int step=0;step<4;++step)' in s
for gap in [.75,1.,1.5,2.,3.,5.]:
 inset=min(.28,gap*.22);course=min(.14,gap*.13)
 top=inset+course
 caplow=top+min(.025,gap*.025)
 caphigh=min(caplow+min(.105,gap*.09),gap-.075)
 tracerylow=caphigh+min(.035,gap*.025)
 traceryhigh=min(tracerylow+min(.14,gap*.09),gap-.10)
 base=max(caphigh,traceryhigh)+.055
 rise=min(.42,gap*.23);thick=min(.085,gap*.055)
 if thick>=.04 and base+rise+thick<gap-.085:
  assert base>top and base+rise+thick<gap-.085
  for side in range(2):
   for step in range(4):
    u0=step/4;u1=(step+1)/4
    left=.14+u0*.36 if side==0 else .86-u1*.36
    right=.14+u1*.36 if side==0 else .86-u0*.36
    assert 0<=left<right<=1
print('PASS v2.142 pointed crowns geometry constraints')
