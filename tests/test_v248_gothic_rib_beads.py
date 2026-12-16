from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'curvedVaultRib(impost,center,spring-.075,apex-.075,.055)' in s
assert 'curvedVaultRib(stationImpost,center,spring-.075,apex-.075,.055)' in s
assert 'spring-.075,apex-.075,.028' not in s
assert 'spring-.075,apex-.075,.026' not in s
assert 'halfWidth*springWeight' in s
print('PASS gothic rib bead thresholds')
