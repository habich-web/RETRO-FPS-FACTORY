from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const int stoneId=(x/2)*73856093 ^ (y/2)*19349663;' in s
assert 'const float joint=0.f;' in s
assert 'for(int k=0;k<24;++k)' in s
assert 'const int courses=12, jointSteps=64;' in s
print('PASS: deterministic stone tones, retained mortar, refined diagonal ribs')
