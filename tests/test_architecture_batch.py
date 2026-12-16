import sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from architecture_clearance import plan,validate_plan
class ArchitectureBatch(unittest.TestCase):
 def test_repeatability(self):
  m='#########\n#.......#\n#.......#\n#.......#\n#.......#\n#.......#\n#########\n'
  self.assertEqual(plan(m,42,'crypt'),plan(m,42,'crypt'))
 def test_clearance(self):
  m='#########\n#.......#\n#.......#\n#.......#\n#.......#\n#.......#\n#########\n'
  self.assertFalse(validate_plan(plan(m,42,'crypt')))
 def test_guard(self):
  m='#########\n#...W...#\n#.......#\n#.......#\n#.......#\n#.......#\n#########\n'
  self.assertFalse(validate_plan(plan(m,99,'crypt')))
 def test_all_themes(self):
  m='#########\n#.......#\n#.......#\n#.......#\n#.......#\n#.......#\n#########\n'
  for theme in ('industrial','crypt','reactor','bunker'):
   self.assertFalse(validate_plan(plan(m,42,theme)))
if __name__=='__main__':unittest.main()
