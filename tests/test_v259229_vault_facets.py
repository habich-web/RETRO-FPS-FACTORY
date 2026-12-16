from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.59.229: Profile-following roof bands' in s
assert 'const float mortarTone=' in s
assert 'roofPoint(-.014,v0,.09)' in s
assert 'SINGLE-OWNER VAULT VISIBILITY RECONSTRUCTION' in s
print('Vault facet source contract PASS')
