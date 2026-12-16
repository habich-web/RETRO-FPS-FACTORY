from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('unsigned completedTieRuns=0;')
b=s.index('if(ribs>2)',a)
block=s[a:b]
assert 'if(completedTieRuns>=2){' in block
assert block.index('if(completedTieRuns>=2){') < block.index('if(vaultBlock(center-east')
assert block.index('if(completedTieRuns>=2){') < block.index('for(int petal=0;petal<8;++petal)')
assert '++roomVaultRejectedBosses;' in block
assert 'if(completedTieRuns>=2)++roomVaultOwnedBosses;' not in block
print('PASS boss decoration gated by complete rib submissions')
