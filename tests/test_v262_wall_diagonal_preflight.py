from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('if(!completeCurvedRib(impost,center,spring,apex,.09))')
b=s.index('if(!vaultBlock(pier-along,pier+along,base,spring,cathedral::pierHalfDepth))',a)
c=s.index('const unsigned wallDiagonalCourses=curvedVaultRib',b)
d=s.index('if(wallDiagonalCourses!=24)',c)
e=s.index('springPoints.push_back(impost)',d)
assert a<b<c<d<e
print('PASS wall diagonal preflight and anchor gating')
