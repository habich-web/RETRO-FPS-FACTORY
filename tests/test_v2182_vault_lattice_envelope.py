from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double inset=std::min(.18,vaultReach*.20);' in s
assert 'const double farTie=vaultReach-inset;' in s
assert 'inset+(farTie-inset)*double(cross)/2.0' in s
assert 'inset+(farTie-inset)*(cross==0?0.0:1.0)' in s
assert 'masonryBlock(x,side*inset*.5,springLow,springHigh,width,inset*.5+.075);' in s
assert 'const double depth=side*(.38+cross*(vaultReach-.48));' not in s
for reach in (.301,.35,.48,.8,1.12):
 inset=min(.18,reach*.20);far=reach-inset
 for depth in [inset+(far-inset)*i/2 for i in range(3)]+[inset+(far-inset)*i for i in (0.,1.)]:
  assert 0<=depth<=reach,(reach,depth)
print('PASS: vault cross-ties and ridges stay inside the accepted depth envelope')
