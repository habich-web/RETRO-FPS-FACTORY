import sys,unittest,tempfile,struct,wave
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"generator"))
from build_game import build
class LiveAssetTests(unittest.TestCase):
 def test_reproducible_assets(self):
  with tempfile.TemporaryDirectory() as a,tempfile.TemporaryDirectory() as b:
   build(Path(a),12345);build(Path(b),12345)
   for name in ('enemy_sheet.bmp','weapon_sheet.bmp','fire.wav','impact.wav','pickup.wav','enemy.wav'):
    x=(Path(a)/'assets/generated'/name).read_bytes();y=(Path(b)/'assets/generated'/name).read_bytes();self.assertEqual(x,y)
 def test_audio_valid(self):
  with tempfile.TemporaryDirectory() as d:
   build(Path(d),42)
   with wave.open(str(Path(d)/'assets/generated/fire.wav')) as w:
    self.assertEqual(w.getnchannels(),1);self.assertEqual(w.getframerate(),22050)
 def test_bmp_valid(self):
  with tempfile.TemporaryDirectory() as d:
   build(Path(d),42)
   for n in ('enemy_sheet.bmp','weapon_sheet.bmp'):
    raw=(Path(d)/'assets/generated'/n).read_bytes();self.assertEqual(raw[:2],b'BM');self.assertEqual(struct.unpack_from('<ii',raw,18),(256 if n=='enemy_sheet.bmp' else 128,64))
if __name__=='__main__':unittest.main()
