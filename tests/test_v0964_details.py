import unittest, sys, hashlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from environment_art import material_pixels, MATERIAL_PATTERNS
class DetailTests(unittest.TestCase):
 def test_floor_and_ceiling_distinct_across_themes(self):
  for kind in ('floor','ceiling'):
   for variant in range(3):
    hashes={hashlib.sha256(material_pixels(123,theme,kind,variant)).hexdigest() for theme in MATERIAL_PATTERNS}
    self.assertEqual(len(hashes),4)
 def test_determinism(self):
  for theme in MATERIAL_PATTERNS:
   for kind in ('wall','floor','ceiling'):
    self.assertEqual(material_pixels(42,theme,kind,2),material_pixels(42,theme,kind,2))
 def test_runtime_prop_hook_and_theme_mapping(self):
  root=Path(__file__).resolve().parents[1]
  renderer=(root/'engine/src/renderer.cpp').read_text()
  generator=(root/'generator/build_game.py').read_text()
  self.assertIn('drawAmbientProp(w,x,y,combat.profile.palette',renderer)
  self.assertIn("index(theme) + 4*rng.randrange(2)",generator)
if __name__=='__main__':unittest.main()
