import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from building_blueprint import apply_grand_naves
from generate import generate,collision_safe_route

def test_nave_carves_and_keeps_aisles():
    a=[['#']*35 for _ in range(35)]
    for y in range(5,16):
        for x in range(5,16): a[y][x]='.' if (x+y)%3 else '#'
    result=apply_grand_naves(a,2)
    assert result
    x0,y0,x1,y1=result[0]['bounds']
    assert all(a[y][(x0+x1)//2]=='.' for y in range(y0,y1+1))

def test_special_tiles_preserved():
    a=[['#']*35 for _ in range(35)]
    for y in range(5,16):
        for x in range(5,16): a[y][x]='.'
    a[10][10]='O'
    apply_grand_naves(a,5)
    assert a[10][10]=='O'

def test_reproducibility_and_route():
    for seed in range(8):
        first,exit_pos,_=generate(seed,35)
        assert first==generate(seed,35)[0]
        assert collision_safe_route(first.splitlines(),(1,1),exit_pos,.20)

def test_renderer_hook():
    s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    assert 'void drawGrandNaveRoof(' in s
    assert 'drawGrandNaveRoof(w,x,y,combat.profile.palette,sectorLight)' in s
