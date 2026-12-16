from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
start=s.index('// v2.36: cap the space above adjacent vaulted rooms')
end=s.index('// v2.73: F13',start)
section=s[start:end]
assert 'const auto reciprocalIt=std::find_if(other.walls.begin(),other.walls.end(),' in section
assert 'const bool reciprocal=reciprocalIt!=other.walls.end();' in section
assert 'const bool reciprocal=std::any_of(' not in section
assert 'const double portalTop=std::max(wall.lintel, reciprocalIt->lintel);' in s
print('PASS reciprocal portal iterator compile regression')
