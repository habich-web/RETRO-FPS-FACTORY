from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'vaultBlock(edge.a,edge.b,z,top,.075)' not in s
for token in ('portalSpan*.19','portalSpan*.81','portalSpan*.475','portalSpan*.525','leftShoulder||rightShoulder||centerKey'):
    assert token in s, token
print('PASS portal spandrel slab removal')
