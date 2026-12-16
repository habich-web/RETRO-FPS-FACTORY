from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const bool centerKey=leftShoulder&&rightShoulder&&edgeLengthSquared>=4.0 &&' in s
assert 'traceryPlaced=leftTracery&&rightTracery;' in s
assert 'if(leftShoulder&&rightShoulder)' in s
print('PASS portal support gating')
