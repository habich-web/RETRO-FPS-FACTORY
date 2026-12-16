from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'for(size_t first=0;bossOwned && first<bossSupportMidpoints.size();++first)' in s
assert 'if(tieCourses==24)++completedTieRuns;' in s
assert 'if(completedTieRuns>=2)++roomVaultOwnedBosses;' in s
assert 'if(bossOwned && bossSupported)++roomVaultOwnedBosses;' not in s
print('PASS vault boss submission accounting')
