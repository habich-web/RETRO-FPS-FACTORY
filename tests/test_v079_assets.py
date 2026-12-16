import sys, tempfile, unittest, struct, zlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from build_game import build
class Assets(unittest.TestCase):
 def test_seed_reproducibility_and_pngs(self):
  with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
   x=build(Path(a),123456);y=build(Path(b),123456)
   self.assertEqual(x,y)
   for name in ('wall.png','floor.png','ceiling.png','enemy_sheet.png','weapon_sheet.png'):
    p=Path(a)/'assets/generated'/name;q=Path(b)/'assets/generated'/name
    self.assertEqual(p.read_bytes(),q.read_bytes());self.assertEqual(p.read_bytes()[:8],b'\x89PNG\r\n\x1a\n')
 def test_distinct_seed_changes_art(self):
  with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
   build(Path(a),1);build(Path(b),2)
   self.assertNotEqual((Path(a)/'assets/generated/wall.png').read_bytes(),(Path(b)/'assets/generated/wall.png').read_bytes())
if __name__=='__main__':unittest.main()
