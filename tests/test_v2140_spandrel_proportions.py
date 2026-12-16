from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'availableSpandrel=sharedCeiling-openingTop' in s
assert 'courseHeight=std::min(.14,availableSpandrel*.13)' in s
assert 'vaultRoom.ceil<=vaultRoom.floor || adjacent.ceil<=adjacent.floor' in s
assert 'sharedCeiling-.075' in s
for span in [.75, .9, 1.0, 2.0, 5.0]:
 inset=min(.28,span*.22); height=min(.14,span*.13)
 assert inset>0 and height>0 and inset+height<span-.12
 cap_low=inset+height+min(.025,span*.025)
 cap_high=min(cap_low+min(.105,span*.09),span-.075)
 assert cap_high<=span-.075
print('PASS v2.140 adaptive portal spandrel proportions and roof clearance')
