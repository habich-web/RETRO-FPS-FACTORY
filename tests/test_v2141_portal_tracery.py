from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'roomVaultPortalTraceryPairs' in s
assert 'portal_tracery_pairs=%u' in s
assert 'spanLength>=4.5 && traceryHigh>traceryLow+.035' in s
assert 'sharedCeiling-.10' in s
assert 'traceryLow=capHigh+' in s
for gap in [.75,1.0,1.5,3.0,5.0]:
 inset=min(.28,gap*.22); course=min(.14,gap*.13)
 top=inset+course
 caplow=top+min(.025,gap*.025)
 caphigh=min(caplow+min(.105,gap*.09),gap-.075)
 tracerylow=caphigh+min(.035,gap*.025)
 traceryhigh=min(tracerylow+min(.14,gap*.09),gap-.10)
 if traceryhigh>tracerylow+.035:
  assert tracerylow>top and traceryhigh<=gap-.10
print('PASS v2.141 portal tracery roof and doorway clearance')
