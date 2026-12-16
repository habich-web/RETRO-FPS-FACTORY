from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
start=s.index('The old single header quad made a towering pale slab')
end=s.index('// Portal frame is permanent',start)
block=s[start:end]
assert 'maxHeaderSegments=24' in block and 'doorSpan/.35' in block
assert 'vaultBoundaryElevation(r,p0)' in block and 'vaultBoundaryElevation(r,p1)' in block
assert 'wallQuad(p0,p1,bottom0,bottom1,cap0,cap1,6,art)' in block
assert 'if(std::max(top0,top1)>apertureTop+.01)' in block
assert 'wallQuad(wall.a,wall.b,apertureTop' not in block
assert 'wallQuad(p0,p1,upper,upper,top0,top1,vaulted?6:wall.material,art)' in s
print('PASS: vaulted door headers tessellated to roof profile with basalt, aperture preserved')
