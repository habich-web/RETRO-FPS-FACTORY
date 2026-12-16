from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'bool traceryPlaced=false;' in s
assert 'traceryPlaced=leftTracery||rightTracery;' in s
assert 'if(leftTracery&&rightTracery)++roomVaultPortalTraceryPairs;' in s
assert 'traceryPlaced?traceryHigh:capHigh' in s
assert 'std::max(capHigh,traceryHigh)+.055' not in s
print('PASS portal crown placement consistency')
