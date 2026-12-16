import sys
import unittest
from collections import deque
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate

class OutdoorConnectivity(unittest.TestCase):
    def test_courtyards_connected_and_enclosed(self):
        for seed in range(80):
            level,exit_pos,_=generate(seed,25+2*(seed%8))
            grid=level.splitlines()
            outdoor={(x,y) for y,row in enumerate(grid) for x,c in enumerate(row) if c=='O'}
            self.assertTrue(outdoor)
            self.assertTrue(all(row[0]==row[-1]=='#' for row in grid))
            seen={(1,1)};queue=deque(seen)
            while queue:
                x,y=queue.popleft()
                for nx,ny in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                    if 0<=ny<len(grid) and 0<=nx<len(grid[ny]) and grid[ny][nx]!='#' and (nx,ny) not in seen:
                        seen.add((nx,ny));queue.append((nx,ny))
            self.assertTrue(outdoor<=seen)
            self.assertIn(exit_pos,seen)
    def test_reproducible(self):
        self.assertEqual(generate(124,31),generate(124,31))
if __name__=='__main__':unittest.main()
