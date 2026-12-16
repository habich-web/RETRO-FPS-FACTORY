import sys, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate

class QualityTests(unittest.TestCase):
 def test_many_seeds_have_room_space(self):
  for seed in range(20):
   grid, exit_pos, distance = generate(seed,25)
   rows=grid.splitlines()
   self.assertTrue(any(all(rows[y+dy][x+dx] != '#' for dy in range(3) for dx in range(3)) for y in range(1,22) for x in range(1,22)))
   self.assertGreater(distance,0)
 def test_deterministic_and_distinct(self):
  self.assertEqual(generate(42),generate(42))
  self.assertNotEqual(generate(42)[0],generate(43)[0])
 def test_shared_preflight_script(self):
  root=Path(__file__).resolve().parents[1]
  batch=(root/'tools/build_windows_core.bat').read_text()
  self.assertIn('build_probe.cpp',batch)
  self.assertIn('if errorlevel 1 goto failed',batch)
if __name__=='__main__': unittest.main()
