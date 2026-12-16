from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double shadowSpring=spring-.105;' in s
assert 'completeCurvedRib(a,middle,shadowSpring,shadowRidge,.052)' in s
assert 'completeCurvedRib(b,middle,shadowSpring,shadowRidge,.052)' in s
assert 'const sector::V capHalf=direction*.085;' in s
assert 'capHigh<apex-.025 && capLow>spring' in s
print('PASS layered transverse arches')
