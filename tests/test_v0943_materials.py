import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'generator'))
from build_game import generate_art

class Materials943(unittest.TestCase):
    def render(self, seed):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            generate_art(folder, seed, 'industrial', 'drones', {'weapon_style': 'pulse'})
            manifest = json.loads((folder / 'asset_manifest.json').read_text())
            images = {name: (folder / (name + '.png')).read_bytes() for name in ('wall', 'floor', 'ceiling')}
            for name in images:
                self.assertTrue(images[name].startswith(bytes.fromhex('89504e470d0a1a0a')))
                self.assertTrue((folder / (name + '.bmp')).read_bytes().startswith(b'BM'))
            return manifest, images

    def test_reproducible(self):
        self.assertEqual(self.render(943), self.render(943))

    def test_seed_variation(self):
        self.assertNotEqual(self.render(943)[1]['wall'], self.render(944)[1]['wall'])

    def test_motifs_and_format(self):
        manifest, images = self.render(943)
        self.assertIn(manifest['material_motif'], ('panels', 'masonry', 'ribs', 'tiles'))
        self.assertEqual(manifest['format'], 'PNG RGB')
        self.assertEqual(len(images), 3)

if __name__ == '__main__':
    unittest.main()
