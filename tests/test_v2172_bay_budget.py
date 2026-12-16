from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.172: Keep every retained 4m structural bay boundary')
b=s.index('for(size_t ix=0;ix+1<wallCuts.size();++ix)',a)
section=s[a:b]
assert 'std::floor((double(i)+.5)*count/double(kept))' in section
assert 'const int kept=std::min(31' in section
assert 'while(int(wallCuts.size())<desiredCells)' in section
assert 'wallCuts.push_back(midpoint)' in section
assert 'wallCuts.push_back(1.0)' in section
assert 'wallCuts[ix*(wallCuts.size()-1)/31]' not in section
assert 'std::sort(wallCuts.begin(),wallCuts.end())' in section
print('PASS: structural bay boundaries protected from decimation')
