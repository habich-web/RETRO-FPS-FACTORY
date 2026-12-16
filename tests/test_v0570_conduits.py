from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
def test_conduits_are_on_solid_walls():
    a=s.index('void drawCathedralPowerBays(')
    b=s.index('void drawRenaissanceFacade(',a)
    fn=s[a:b]
    assert 'if(w.solid(nx,ny))continue;' in fn
    assert 'warmConduit' in fn
    assert 'wallMountedBox(x,y,face,.24,.76,.216,.229,.13,.16)' in fn
    assert 'wallMountedBox(x,y,face,.24,.76,.216,.229,.86,.89)' in fn
    assert 'fixtureHash(x/5,y/5,palette+570)' in fn
