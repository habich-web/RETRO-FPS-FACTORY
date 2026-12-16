from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.116: carved limestone bead beneath each validated transverse" in s
assert "if(!inside){++roomVaultSkippedSpans;continue;}" in s
assert "curvedVaultRib(a,middle,spring-.065,ridge-.065,.023)" in s
assert "curvedVaultRib(b,middle,spring-.065,ridge-.065,.023)" in s
assert "for(int petal=0;petal<8;++petal)" in s
assert "vaultBlock(from,to,apex-.285,apex-.245,.055)" in s
assert "if(bossOwned && bossSupported){" in s
print("v2.116 vault crown and crossrib checks PASS")
