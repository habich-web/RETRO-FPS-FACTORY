"""v0.9.86 building geometry, deterministic layouts, entrances and clearance."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate,collision_safe_route
from building_blueprint import apply_service_annex

def test_annex_real_geometry_and_doors():
    n=39
    grid=[list('#'*n) for _ in range(n)]
    for y in range(1,n-1):
        for x in range(1,n-1):grid[y][x]='.'
    rooms=apply_service_annex(grid,123)
    assert [r['type'] for r in rooms]==['maintenance','utilities']
    assert sum(c=='#' for row in grid[2:-2] for c in row[2:-2])>20
    for room in rooms:
        a,b,c,d=room['bounds']
        assert a<=c and b<=d
        assert any(grid[y][x]=='.' for y in range(b,d+1) for x in range(a,c+1))
    # Both exterior walls contain two-tile doors with open approaches.
    left=rooms[0]['bounds'][0]-1
    right=rooms[1]['bounds'][2]+1
    for x in (left,right):
        assert any(grid[y][x]==grid[y+1][x]=='.' and
                   grid[y][x-1]==grid[y][x+1]=='.'
                   for y in range(2,n-3))

def test_seeded_maps_remain_reachable_and_diverse():
    for size in (25,35,39):
        layouts=[]
        for seed in (4,9,17,33,85):
            level,exit_pos,_=generate(seed,size)
            assert level==generate(seed,size)[0]
            assert collision_safe_route(level.splitlines(),(1,1),exit_pos,.20)
            assert all(c=='#' for c in level.splitlines()[0])
            assert 'E' in level
            layouts.append(level)
        assert len(set(layouts))==len(layouts)

def test_annex_skips_courtyard_and_elevated_tiles():
    n=39
    grid=[list('.'*n) for _ in range(n)]
    for i in range(n):grid[0][i]=grid[-1][i]=grid[i][0]=grid[i][-1]='#'
    for y in range(14,23):
        for x in range(14,23):grid[y][x]='O'
    grid[8][8]='s';grid[8][9]='C';grid[8][10]='S'
    apply_service_annex(grid,42)
    assert all(grid[y][x]=='O' for y in range(14,23) for x in range(14,23))
    assert grid[8][8:11]==list('sCS')
