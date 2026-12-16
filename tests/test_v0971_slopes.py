import sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate
class SlopeTests(unittest.TestCase):
 def test_ramps_and_stairs_and_bounds(self):
  ramps=stairs=0
  for seed in range(80):
   level,exit_pos,_=generate(seed)
   rows=level.splitlines();n=len(rows)
   assert all(len(r)==n for r in rows)
   assert all(c=='#' for c in rows[0]+rows[-1])
   for y,row in enumerate(rows):
    for x,c in enumerate(row):
     if c=='r':
      ramps+=1;self.assertEqual(row[x:x+3],'rCR')
     if c=='s':
      stairs+=1;self.assertEqual(row[x:x+3],'sCS')
     if c in 'rRsSC':
      self.assertTrue(1<x<n-2 and 1<y<n-2)
  self.assertGreater(ramps,40);self.assertGreater(stairs,20)
 def test_determinism(self):
  self.assertEqual(generate(11),generate(11))
if __name__=='__main__':unittest.main()
