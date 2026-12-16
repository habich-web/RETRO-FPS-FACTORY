import sys
from pathlib import Path
from collections import deque
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate
from building_blueprint import apply_blueprint

def test_seeded_building_wing():
    for n in (25,35,39):
        for seed in (0,1,77,1024):
            a=generate(seed,n);assert a==generate(seed,n)
            lines=a[0].splitlines();assert len(lines)==n and all(len(row)==n for row in lines)
            assert all(ch=='#' for ch in lines[0]+lines[-1]);assert all(row[0]==row[-1]=='#' for row in lines)
            start=(1,1); seen={start};q=deque([start]); walk=set('.OErRsSC')
            while q:
                x,y=q.popleft()
                for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                    v=(x+dx,y+dy)
                    if v not in seen and lines[v[1]][v[0]] in walk:seen.add(v);q.append(v)
            assert sum(ch in walk for row in lines for ch in row)==len(seen),(seed,n)

def test_blueprint_partition_geometry():
    n=35; grid=[list('#'*n) for _ in range(n)]
    for y in range(1,n-1):
        for x in range(1,n-1):grid[y][x]='.'
    rooms=apply_blueprint(grid,77)
    assert len(rooms)==3 and [r['type'] for r in rooms]==['workshop','storage','control']
    assert all(r['bounds'][0]<=r['bounds'][2] for r in rooms)
    assert any('#' in ''.join(row[2:-2]) for row in grid[2:-2])

def test_renderer_facades():
    src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    assert 'drawExteriorFacade(w,x,y,shade*sectorLight)' in src
    assert 'wallMountedBox(x,y,face' in src
