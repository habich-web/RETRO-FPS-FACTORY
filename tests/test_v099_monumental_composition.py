import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate, collision_safe_route

def test_layout():
    for size in (25,27,31,41):
        for seed in (0,1,7,42):
            level,exit_pos,_=generate(seed,size)
            rows=level.splitlines()
            assert len(rows)==size and all(len(r)==size for r in rows)
            assert level==generate(seed,size)[0]
            hx,hy=(size-11)//2,(size-9)//2
            cx=hx+5
            for y in range(hy-3,hy+12):
                for x in range(cx-1,cx+2):
                    assert rows[y][x] not in '#W', (size,seed,x,y)
            assert collision_safe_route(rows,(1,1),exit_pos,.20)
            assert rows[hy+1][hx+1]=='#' and rows[hy+1][hx+8]=='#'
    print('PASS: 16 deterministic monumental layouts, axial sightlines, accessible exits')
if __name__=='__main__': test_layout()
