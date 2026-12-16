from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'engine/src/renderer.cpp').read_text()
def test_rendered_fixtures_integrated():
    assert 'void drawFunctionalInteriors(' in s
    assert 'drawFunctionalInteriors(w,x,y,combat.profile.palette,shade*sectorLight);' in s
    for name in ('Control room:', 'Storage/workshop:', 'Laboratory/service:', 'facade bays:'):
        assert name in s

def test_fixture_collision_and_depth_contract():
    fn=s.split('void drawFunctionalInteriors(')[1].split('// Ceiling coffers')[0]
    assert 'if(w.solid(nx,ny))continue;' in fn
    assert 'wallMountedBox(' in fn
    assert 'architecturalTextures' in fn
    assert 'glDisable(GL_TEXTURE_2D)' in fn

def test_preservation():
    for token in ('drawComposedCeiling(', 'drawExteriorFacade(', 'drawComposedWall(', 'moving?std::sin(e.phase*11.0)'):
        assert token in s
