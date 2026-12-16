import sys,unittest,tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from build_game import build
class V082Features(unittest.TestCase):
 def test_mixed_audio_voices_present(self):
  s=(Path(__file__).resolve().parents[1]/'engine/src/game_audio.cpp').read_text()
  self.assertIn('kVoices=8',s)
  self.assertIn('SDL_GetAudioStreamQueued',s)
 def test_deterministic_generated_assets(self):
  with tempfile.TemporaryDirectory() as a,tempfile.TemporaryDirectory() as b:
   build(Path(a),12345);build(Path(b),12345)
   for name in ('enemy_sheet.bmp','weapon_sheet.bmp','fire.wav'):
    self.assertEqual((Path(a)/'assets/generated'/name).read_bytes(),(Path(b)/'assets/generated'/name).read_bytes())
 def test_faction_variants_defined(self):
  s=(Path(__file__).resolve().parents[1]/'generator/build_game.py').read_text()
  for faction in ('drones','sentinels','cultists','mutants','raiders','spectres'):
   self.assertIn("'"+faction+"'",s)
if __name__=='__main__':unittest.main()
