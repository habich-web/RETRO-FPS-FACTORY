from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
start=s.index('const bool connectedArch=leftRib==24 && rightRib==24;')
end=s.index('// v2.116: carved limestone bead',start)
section=s[start:end]
assert section.count('emittedPerimeterSpans.emplace_back(a,b);')==1
assert section.index('if(connectedArch){') < section.index('emittedPerimeterSpans.emplace_back(a,b);')
assert s.count('emittedPerimeterSpans.emplace_back(a,b);')==1
print('PASS complete-arch span registration')
