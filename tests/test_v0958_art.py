"""Graphics pipeline regression checks; no third-party packages needed."""
import json
import struct
import tempfile
import unittest
from pathlib import Path
from generator.build_game import generate_art

class ArtContract(unittest.TestCase):
    def test_factions_and_animation_frames(self):
        for faction in ('drones','sentinels','cultists','mutants','raiders','spectres'):
            with self.subTest(faction=faction), tempfile.TemporaryDirectory() as tmp:
                directory=Path(tmp)
                generate_art(directory,12345,'reactor',faction,{'weapon_style':'plasma'})
                enemy=(directory/'enemy_sheet.bmp').read_bytes()
                weapon=(directory/'weapon_sheet.bmp').read_bytes()
                self.assertEqual(struct.unpack_from('<ii',enemy,18),(256,64))
                self.assertEqual(struct.unpack_from('<ii',weapon,18),(128,64))
                self.assertNotEqual(enemy[54+12*768:54+13*768],enemy[54+32*768:54+33*768])
                meta=json.loads((directory/'asset_manifest.json').read_text())
                self.assertEqual(meta['enemy_frames'],4)
                self.assertEqual(meta['enemy_background_key'],[8,10,16])
                self.assertTrue(meta['enemy_helmet_and_chest_detail'])
                self.assertTrue(meta['weapon_muzzle_glint'])

if __name__=='__main__':unittest.main()
