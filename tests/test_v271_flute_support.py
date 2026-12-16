from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const bool lowerFlute=vaultBlock(fluteCenter-along*.24' in s
assert 'if(lowerFlute) vaultBlock(fluteCenter-along*.24' in s
print('PASS supported primary flute courses')
