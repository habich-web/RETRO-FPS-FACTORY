import sys,unittest
from pathlib import Path
from collections import deque
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate
from build_game import build
import tempfile
class LevelArchitectureTests(unittest.TestCase):
 def test_connected_and_reproducible(self):
  for seed in range(30):
   level,ex,d=generate(seed,25+2*(seed%8))
   self.assertEqual(level,generate(seed,25+2*(seed%8))[0])
   rows=level.splitlines(); floors={(x,y) for y,row in enumerate(rows) for x,ch in enumerate(row) if ch in '.E'}
   seen={(1,1)}; q=deque(seen)
   while q:
    x,y=q.popleft()
    for p in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
     if p in floors and p not in seen:seen.add(p);q.append(p)
   self.assertEqual(seen,floors)
   self.assertEqual(rows[ex[1]][ex[0]],'E')
   self.assertGreater(d,0)
 def test_encounter_and_landmark_profiles(self):
  with tempfile.TemporaryDirectory() as td:
   m=build(Path(td),42)
   self.assertEqual(m['version'],'0.9.1')
   self.assertIn(m['encounter_style'],('ambush','patrol','siege','skirmish'))
   self.assertIn(m['landmark_style'],('foundry','sanctum','core','command'))
if __name__=='__main__':unittest.main()
