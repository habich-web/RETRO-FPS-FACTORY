from pathlib import Path
import re
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
def section(a,b):return s[s.index(a):s.index(b,s.index(a))]
for a,b,n in [('void drawSuspendedGallery(','void drawComposedCeiling(',11),('void drawProceduralLuminaire(','void loadGeneratedMaterials(',4)]:
 c=section(a,b)
 assert c.count('glBegin(GL_QUADS)')==1 and c.count('glEnd();')==1
 assert 'architecturalBox(' not in c and c.count('emitArchitecturalBox(')==n
 assert c.index('glBegin(GL_QUADS)')<c.index('emitArchitecturalBox(')<c.index('glEnd();')
 print('PASS',a,n,'source cuboid emission sites')
c=section('if(localCeilingClear && !outdoor(w,x,y)','// v0.9.65:')
assert c.count('glBegin(GL_QUADS)')==1 and c.count('glEnd();')==1 and c.count('emitArchitecturalBox(')==11
assert 'architecturalBox(' not in c
print('PASS interior ceiling 11 cuboids in one batch')
c=section('if(!outdoor(w,x,y)){\n    const bool roofEdgeW','// v0.59:')
assert c.count('glBegin(GL_QUADS)')==1 and c.count('glEnd();')==1 and c.count('emitArchitecturalBox(')==4
print('PASS roof edge conditional batching')
