from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
def test_cornice_bounded_to_solid_bay():
    assert 'v2.122: monumental stepped wall-bay cornice' in s
    assert 'if(cathedralBayType==1 && panelHigh-panelLow>3.15' in s
    assert 'const double courseHalf=std::min(frameHalf,half*.68)' in s
    assert 'const int blocks=6;' in s
    assert 'if(z>=panelHigh-.06) break;' in s

def test_avoid_opaque_overlays():
    section=s.split('// v2.122: monumental stepped wall-bay cornice')[1].split('// v2.118: paired carved tracery')[0]
    assert 'auditedBegin(GL_QUADS)' not in section
    assert 'if(x1<=x0) continue;' in section
