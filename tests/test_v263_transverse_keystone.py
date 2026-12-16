from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double keyHalfLength=std::min(.115,span*.035);' in s
assert 'const double keyTop=std::min(ridge+.035,apex-.045);' in s
assert "// v2.263: a completed transverse arch" in s
assert 'middle+archAxis*keyHalfLength' in s
print('PASS transverse keystone')
