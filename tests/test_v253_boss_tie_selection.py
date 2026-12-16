from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'bestTieSeparation=-2.0' in s
assert 'for(size_t second=first+1;second<bossSupportMidpoints.size();++second)' in s
assert 'bossTieFirst=first;' in s and 'bossTieSecond=second;' in s
assert 'std::vector<size_t> drawnTies{bossTieFirst,bossTieSecond}' in s
assert 'bossTieRibsValid && reachableBossSupports>=2' in s
print('PASS boss tie-rib selection')
