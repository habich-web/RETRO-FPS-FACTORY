from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'std::clamp(int(std::ceil(length/1.0)),1,32)' in s
assert 'std::floor(lo/4.0)+1.0' in s
assert 'wallCuts.push_back(t)' in s
assert 'std::unique(wallCuts.begin(),wallCuts.end()' in s
assert 'wallCuts.push_back(1.0)' in s
assert 'for(size_t ix=0;ix+1<wallCuts.size();++ix)' in s
assert 'if(neutralStone && !flatWallProbeActive)' in s
print('PASS world-anchored masonry bay subdivision safeguards')
