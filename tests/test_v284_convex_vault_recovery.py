from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'ADAPTIVE_VAULT_CONVEX_RECOVERY' in s
assert 'ADAPTIVE_VAULT_UNFILLED' in s
assert 'if(convexRemainder)' in s
assert 'sgn*sector::cross(b-a,c-b)<=1e-10' in s
assert 'ids.clear();' in s
print('PASS adaptive_vault_convex_recovery')
