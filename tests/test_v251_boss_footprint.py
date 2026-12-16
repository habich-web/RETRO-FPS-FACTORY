from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'for(int ring=1;ring<=2 && bossOwned;++ring)' in s
assert 'for(int probe=0;probe<24 && bossOwned;++probe)' in s
assert 'for(int k=0;k<=samples;++k)' in s
assert 'const bool bossSupported=localPerimeterLinks>=2' in s
print('PASS boss footprint and support corridor source regression')
