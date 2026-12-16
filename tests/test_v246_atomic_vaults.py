from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'auto completeCurvedRib=' in s
assert 'if(!completeCurvedRib(from,to,spring,apex,halfWidth))return 0u;' in s
assert 'if(!completeCurvedRib(a,middle,spring,ridge,.075) ||' in s
assert 'completeCurvedRib(b,middle,spring-.065,ridge-.065,.05)' in s
assert 'curvedVaultRib(a,middle,spring-.065,ridge-.065,.023)' not in s
print('PASS atomic vault preflight and limestone molding')
