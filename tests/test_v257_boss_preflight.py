from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'std::vector<bool> validBossTies(bossSupportMidpoints.size(),false);' in s
assert 'if(!validBossTies[first] || aLength<.001)continue;' in s
assert 'if(!validBossTies[second] || bLength<.001)continue;' in s
assert 'if(distinct && validBossTies[candidate])drawnTies.push_back(candidate);' in s
assert 'if(bossPieces>0)++roomVaultOwnedBosses;' in s
print('PASS boss preflight and submitted geometry accounting')
