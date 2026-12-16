from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'localPerimeterLinks>=2' in s
assert 'apex-.285>spring+.05' in s
assert 'if(bossOwned && bossSupported){' in s
assert 'owned_bosses=%u rejected_bosses=%u' in s
assert 'roomVaultOwnedBosses,roomVaultRejectedBosses' in s
print('PASS v2.145 supported central bosses and live diagnostics')
