import pathlib,sys,tempfile,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'generator'))
from build_game import generate_art,verify_sprite_assets
class SpritePipelineTest(unittest.TestCase):
 def test_all_factions(self):
  for faction in ('drones','cultists','mutants','sentinels','raiders','spectres'):
   with self.subTest(faction=faction),tempfile.TemporaryDirectory() as temp:
    path=pathlib.Path(temp)
    generate_art(path,1234,'industrial',faction,{'weapon_style':'kinetic'})
    verify_sprite_assets(path)
    self.assertTrue((path/'enemy_sheet.png').exists())
    self.assertTrue((path/'weapon_sheet.png').exists())
 def test_missing_file_fails(self):
  with tempfile.TemporaryDirectory() as temp:
   with self.assertRaises(FileNotFoundError):verify_sprite_assets(pathlib.Path(temp))
if __name__=='__main__':unittest.main()
