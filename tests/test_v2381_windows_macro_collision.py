from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const auto near=' not in s
assert 'const auto pointsCoincide=' in s
assert s.count('pointsCoincide(')==4
assert 'if(reciprocal&&!r.outdoor&&!other.outdoor &&' in s
print('Windows macro collision regression: PASS')
