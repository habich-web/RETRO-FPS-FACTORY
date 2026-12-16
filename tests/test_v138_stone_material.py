from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'const int stoneFamily=int((seed>>12)&3u);' in s
assert 'const auto stoneColor=' in s
assert 'stoneColor(.58f*joint);' in s
assert 'stoneColor(.72f*joint,.015f);' in s
assert 'stoneColor(brightness*(.65f+.045f*(segment%2)));' in s
assert '(.67+stoneWarm)*base+.13*warm+.025*cool' in s
print('PASS v1.38 cathedral material coherence')
