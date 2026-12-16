import sys
import tempfile
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'generator'))
from build_game import build
class FreshGameTests(unittest.TestCase):
 def test_reproducible_seed(self):
  with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
   x=build(Path(a), 123456);y=build(Path(b), 123456)
   self.assertEqual(x,y)
   self.assertEqual((Path(a)/'games/default/level.txt').read_bytes(),(Path(b)/'games/default/level.txt').read_bytes())
 def test_different_seeds_change_games(self):
  with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
   x=build(Path(a), 123456);y=build(Path(b), 123457)
   self.assertNotEqual(x['sha256'],y['sha256'])
 def test_build_invokes_generation(self):
  s=(ROOT/'tools/build_windows_core.bat').read_text()
  self.assertIn('generator\\build_game.py',s)
  self.assertIn('RFF_GAME_SEED',s)
if __name__=='__main__':unittest.main()
