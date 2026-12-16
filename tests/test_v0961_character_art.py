"""v0.9.61 sprite format, determinism and animation regression tests."""
import unittest
from generator.sprite_art import enemy_sheet, weapon_sheet, KEY

class CharacterArtTest(unittest.TestCase):
 def test_six_distinct_factions_and_four_frames(self):
  sprites=[]
  for faction in ('drones','cultists','mutants','sentinels','raiders','spectres'):
   sheet=enemy_sheet(123,faction)
   self.assertEqual(len(sheet),256*64*3)
   frames=[bytes(b''.join(sheet[(y*256+64*f)*3:(y*256+64*f+64)*3] for y in range(64))) for f in range(4)]
   self.assertEqual(len(set(frames)),4)
   self.assertIn(bytes(KEY),frames[0])
   self.assertTrue(any(frames[0][i:i+3]!=bytes(KEY) for i in range(0,len(frames[0]),3)))
   self.assertEqual(sheet,enemy_sheet(123,faction))
   sprites.append(bytes(sheet))
  self.assertEqual(len(set(sprites)),6)
 def test_weapon_styles_and_firing_frames(self):
  for style in ('pulse','kinetic','arc','plasma','precision'):
   sheet=weapon_sheet(123,style)
   self.assertEqual(len(sheet),128*64*3)
   self.assertNotEqual(b''.join(sheet[(y*128)*3:(y*128+64)*3] for y in range(64)),
                       b''.join(sheet[(y*128+64)*3:(y*128+128)*3] for y in range(64)))
if __name__=='__main__':unittest.main()
