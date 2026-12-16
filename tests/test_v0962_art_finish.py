import unittest
from generator.sprite_art import enemy_sheet,weapon_sheet,KEY
class ArtFinish(unittest.TestCase):
 def test_enemy_factions(self):
  sheets=[bytes(enemy_sheet(42,f)) for f in ('drones','sentinels','cultists','mutants','raiders','spectres')]
  self.assertEqual(len(set(sheets)),6)
  for s in sheets:self.assertEqual(len(s),256*64*3);self.assertIn(bytes(KEY),s)
 def test_seed_and_weapon(self):
  self.assertEqual(enemy_sheet(4,'mutants'),enemy_sheet(4,'mutants'))
  self.assertNotEqual(enemy_sheet(4,'mutants'),enemy_sheet(5,'mutants'))
  for st in ('pulse','kinetic','arc','plasma','precision'):
   self.assertEqual(len(weapon_sheet(4,st)),128*64*3)
if __name__=='__main__':unittest.main()
