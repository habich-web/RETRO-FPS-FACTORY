import tempfile, unittest, sys, json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from build_game import generate_art
class RoomMaterials(unittest.TestCase):
 def test_variants_and_reproducibility(self):
  profile={'weapon_style':'pulse'}
  with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
   for folder in (a,b): generate_art(Path(folder),144,'industrial','drones',profile)
   for kind in ('wall','floor','ceiling'):
    images=[]
    for suffix in ('','_1','_2'):
     name=kind+suffix+'.bmp'; data=(Path(a)/name).read_bytes()
     self.assertEqual(data[:2],b'BM'); self.assertEqual(data,(Path(b)/name).read_bytes()); images.append(data)
    self.assertEqual(len(set(images)),3)
   manifest=json.loads((Path(a)/'asset_manifest.json').read_text())
   self.assertEqual(len(manifest['room_material_variants']),3)
