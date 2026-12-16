from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'RETRO FPS FACTORY 1.86.0' in s
assert 'roomFacingNormal(r,edge)' in s and 'roomFacingNormal(r,delta)' in s
assert 'roomFacingNormal(r,d)' in s
assert 'v1.86: A backed blind arcade rather than a free-standing black doorway.' in s
assert 'const sector::V panelCenter=center+inward*.045;' in s
assert 'for(int course=1;course<7;++course)' in s
assert 'v1.86: shallow stone courses tie the tall shaft' in s
assert 'if(sectorArchitectureDiagnostic!=2)wallQuad' in s
assert 'SDLK_F8' in s and 'SDLK_F9' in s
assert 'sectorArchitectureDiagnostic==1' in s
assert 'sectorArchitectureDiagnostic==2' in s
assert 'const double length=std::sqrt(sector::len2(edge));' in s
print('PASS v1.86 source regression checks (not Windows or visual runtime)')
