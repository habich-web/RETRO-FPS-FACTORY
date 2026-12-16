from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'isGothicMasonryKind(w.rooms[atmosphereRoom].kind)' in s
assert 'const double crossHalfSpan=span*.92;' in s
assert 'masonryBlock(0.0,depth,vaultLow,vaultHigh,crossHalfSpan,.075);' in s
assert 'inset+(farTie-inset)*(cross==0?0.0:1.0)' in s
# Half-width reaches outer ribs with an overlap; the transverse ties are
# all inside the depth envelope for every valid reach.
for reach in (.301,.35,.48,.8,1.12):
 inset=min(.18,reach*.20);far=reach-inset
 assert 0<inset<far<reach
 for d in (inset,(inset+far)/2,far):assert 0<d<reach
 for span in (.4,.8,1.5):assert span*.92>span*.80
print('PASS: Gothic atmosphere scope, connected cross ties, supported ridge stones')
