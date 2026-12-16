from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double availableHeight=room.ceil-assemblyBottom-.25;' in s
assert 'std::clamp(availableHeight-.82,1.78,3.65)' in s
assert 'archTop <= room.ceil-.18' in s
assert 'shaftLow,shaftHigh,.075,.065' in s
assert 'reliefDepth=.025' in s
assert 'assemblyStats.meshBlocks+=2;assemblyStats.crownBlocks+=2;' in s
assert 'if(!hideAssemblyMeshes){' in s
assert 'Reserve every accepted component identically in both A/B modes' in s
print('PASS: proportional bays, detailed crown and A/B reservation preserved')
