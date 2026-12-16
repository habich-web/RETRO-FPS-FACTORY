from pathlib import Path

def test_sector_atmosphere_is_deterministic():
    src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    assert 'static SectorAtmosphere sectorAtmosphere' in src
    assert 'const unsigned sx=' in src
    assert 'lampPool(x,y)' in src
    assert 'atmosphere.r' in src and 'atmosphere.g' in src and 'atmosphere.b' in src

def test_atmosphere_preserves_render_and_no_random_state():
    src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    segment=src.split('// v0.9.45:')[1].split('void renderScene')[0]
    assert 'rand(' not in segment and 'random_device' not in segment
    assert 'glFogfv(GL_FOG_COLOR,fogTint)' in src
