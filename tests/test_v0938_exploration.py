import sys
import unittest
from pathlib import Path
from collections import deque
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate

class ExplorationTests(unittest.TestCase):
    def test_all_floor_cells_reachable(self):
        for size in (9, 15, 25, 41, 65):
            for seed in (0,1,17,100,999):
                level, exit_pos, distance = generate(seed,size)
                rows=level.splitlines()
                self.assertTrue(all(len(r)==size for r in rows))
                self.assertTrue(all(c=='#' for c in rows[0]+rows[-1]))
                self.assertTrue(all(r[0]==r[-1]=='#' for r in rows))
                walk={(x,y) for y,r in enumerate(rows) for x,c in enumerate(r) if c in '.E'}
                seen={(1,1)};q=deque(seen)
                while q:
                    x,y=q.popleft()
                    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                        p=(x+dx,y+dy)
                        if p in walk and p not in seen:seen.add(p);q.append(p)
                self.assertEqual(seen,walk,(size,seed))
                self.assertIn(exit_pos,walk)
                self.assertEqual(rows[exit_pos[1]][exit_pos[0]],'E')
                self.assertGreaterEqual(distance,0)
    def test_determinism(self):
        for seed in (4, 19, 12345):
            self.assertEqual(generate(seed,25),generate(seed,25))
            self.assertNotEqual(generate(seed,25)[0],generate(seed+1,25)[0])

if __name__=='__main__':unittest.main()
