import sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from sprite_art import enemy_sheet,weapon_sheet,PALETTES,KEY
class ProceduralArtFactoryTests(unittest.TestCase):
 def test_all_factions(self):
  for faction in PALETTES:
   with self.subTest(faction=faction):
    data=enemy_sheet(1234,faction)
    self.assertEqual(len(data),256*64*3)
    self.assertNotEqual(data,bytes(KEY)*(256*64))
 def test_all_weapons(self):
  for style in ('pulse','kinetic','arc','plasma','precision'):
   with self.subTest(style=style):self.assertEqual(len(weapon_sheet(1234,style)),128*64*3)
 def test_repeatable(self):
  self.assertEqual(enemy_sheet(777,'drones'),enemy_sheet(777,'drones'))
  self.assertEqual(weapon_sheet(777,'plasma'),weapon_sheet(777,'plasma'))
 def test_seed_changes_actual_pixels(self):
  for faction in PALETTES:self.assertNotEqual(enemy_sheet(123,faction),enemy_sheet(9876,faction))
  for style in ('pulse','kinetic','arc','plasma','precision'):
   self.assertNotEqual(weapon_sheet(123,style),weapon_sheet(9876,style))
 def test_key_preserved(self):
  for data in (enemy_sheet(42,'raiders'),weapon_sheet(42,'arc')):
   self.assertEqual(tuple(data[:3]),KEY)
if __name__=='__main__':unittest.main()
