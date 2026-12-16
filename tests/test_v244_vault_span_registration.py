from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('if(!inside){++roomVaultSkippedSpans;continue;}',s.index('std::vector<std::pair<sector::V,sector::V>> emittedPerimeterSpans'))
b=s.index('const unsigned leftRib=curvedVaultRib',a)
chunk=s[a:b]
assert chunk.index('ridge+.015>=apex')<chunk.index('emittedPerimeterSpans.emplace_back(a,b)')
assert chunk.index('emittedPerimeterSpans.emplace_back(a,b)')<len(chunk)
print('PASS validated vault span registration')
