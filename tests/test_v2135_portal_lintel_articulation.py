from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('// v2.135: Articulate the portal lintel');b=s.index('// v2.59.292: bay stations',a)
s=s[a:b]
assert 'const double capLow=top+std::min(.025,availableSpandrel*.025);' in s
assert 'std::min(capLow+std::min(.105,availableSpandrel*.09),sharedCeiling-.075)' in s
assert 'spanLength>=3.2' in s
assert 'edge.a+span*.39' in s and 'edge.a+span*.61' in s
assert 'edge.a+span*.46' in s and 'edge.a+span*.54' in s
assert 'std::min(top+std::min(.205,availableSpandrel*.18),sharedCeiling-.075)' in s
assert 'if(keyHigh>keyLow+.025)' in s
print('PASS bounded portal lintel articulation')
