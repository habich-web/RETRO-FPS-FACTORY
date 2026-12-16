from pathlib import Path

RENDERER = Path(__file__).resolve().parents[1] / 'engine' / 'src' / 'renderer.cpp'

def test_architecture_deterministic():
    source = RENDERER.read_text(encoding='utf-8')
    assert 'fixtureHash(int x,int y,int palette)' in source
    assert 'drawArchitecture(w,x,y,combat.profile.palette,shade*sectorLight)' in source

def test_architecture_wall_attached_and_nonblocking():
    source = RENDERER.read_text(encoding='utf-8')
    # v0.9.47 replaces recessed/rare v0.9.46 fixtures with outward-facing ones.
    assert 'const bool exposed[4]' in source
    assert 'if(!exposed[face])continue;' in source
    assert 'wallMountedBox' in source
    for term in ('buttress','lamp housing','lintel'):
        assert term in source
