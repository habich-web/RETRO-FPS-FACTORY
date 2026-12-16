from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(leftShoulder&&rightShoulder)' in s
assert 'if(keyHigh>keyLow+.025 && upperLeft && upperRight)' in s
assert 'if(upperLeft && upperRight && spanLength>=4.5' in s
assert 'if(upperLeft && upperRight && spanLength>=5.2' in s
assert 'if(leftShoulder||rightShoulder||centerKey)' not in s
print('PASS portal anchoring guards')
