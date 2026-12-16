import sys
import unittest
from collections import deque
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate
class GeneratorTests(unittest.TestCase):
 def test_deterministic(self):
  self.assertEqual(generate(123),generate(123))
  self.assertNotEqual(generate(123)[0],generate(124)[0])
 def test_reachability(self):
  for seed in range(100):
   level,exit_pos,distance=generate(seed,25)
   rows=level.splitlines();seen={(1,1)};queue=deque([(1,1)])
   while queue:
    x,y=queue.popleft()
    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
     q=(x+dx,y+dy)
     if 0<=q[1]<25 and 0<=q[0]<25 and rows[q[1]][q[0]]!='#' and q not in seen:
      seen.add(q);queue.append(q)
   self.assertIn(exit_pos,seen)
   self.assertGreater(distance,0)
 def test_invalid_size(self):
  with self.assertRaises(ValueError):generate(1,8)
if __name__=='__main__':unittest.main()
