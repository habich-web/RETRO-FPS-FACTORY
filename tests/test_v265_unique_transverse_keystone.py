from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('const double keyHalfLength=std::min(.115,span*.035);')==1
assert 'const sector::V capHalf=direction*.085;' not in s
assert 'const double capLow=ridge-.085;' not in s
assert 'const double shadowSpring=spring-.105;' in s
assert 'const bool connectedArch=leftRib==24 && rightRib==24;' in s
print('PASS unique transverse keystone')
