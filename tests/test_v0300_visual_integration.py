import sys, unittest, hashlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from environment_art import material_pixels

class VisualIntegration(unittest.TestCase):
    def test_repeatable(self):
        for theme in ('industrial','crypt','reactor','bunker'):
            self.assertEqual(material_pixels(123,theme,'wall',1),material_pixels(123,theme,'wall',1))
    def test_seed_diversity(self):
        for theme in ('industrial','crypt','reactor','bunker'):
            variants={hashlib.sha256(material_pixels(i,theme,'wall',0)).hexdigest() for i in range(12)}
            self.assertGreaterEqual(len(variants),10)
    def test_all_material_slots(self):
        for theme in ('industrial','crypt','reactor','bunker'):
            for kind in ('wall','floor','ceiling'):
                for variant in range(3):
                    self.assertEqual(len(material_pixels(42,theme,kind,variant)),64*64*3)
if __name__=='__main__':unittest.main()
