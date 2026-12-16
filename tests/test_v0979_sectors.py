from pathlib import Path
import sys
from collections import deque
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'generator'))
from generate import generate

def test_real_window_geometry_and_collision():
    renderer=(ROOT/'engine/src/renderer.cpp').read_text()
    world=(ROOT/'engine/src/world.cpp').read_text()
    assert "if(w.rows[y][x]=='W'){drawWindowSector(w,x,y);continue;}" in renderer
    assert 'architecturalTexturedBox' in renderer.split('void drawWindowSector(')[1].split('void wallMountedBox(')[0]
    assert "rows[y][x]=='W'" in world and '#W .EORrSsC' in world

def test_portal_lintels():
    renderer=(ROOT/'engine/src/renderer.cpp').read_text()
    assert 'void drawDoorPortal(' in renderer
    assert 'drawDoorPortal(w,x,y);' in renderer

def test_window_clearances_and_reachability():
    seen_windows=0
    for seed in (17,71,79,791,2026):
      for size in (25,35,45):
        text,_,_=generate(seed,size)
        rows=text.splitlines()
        assert all(len(row)==size for row in rows)
        assert all(c=='#' for c in rows[0]+rows[-1])
        for y in range(1,size-1):
          for x in range(1,size-1):
            if rows[y][x]!='W':continue
            seen_windows+=1
            assert ((rows[y][x-1] not in '#W' and rows[y][x+1] not in '#W') or
                    (rows[y-1][x] not in '#W' and rows[y+1][x] not in '#W'))
        walk={(x,y) for y in range(size) for x in range(size) if rows[y][x] not in '#W'}
        q=deque([(1,1)]); visited={(1,1)}
        while q:
          x,y=q.popleft()
          for xx,yy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if (xx,yy) in walk and (xx,yy) not in visited:
              visited.add((xx,yy));q.append((xx,yy))
        assert visited==walk
    assert seen_windows>0
