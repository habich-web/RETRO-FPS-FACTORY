import unittest,sys,hashlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from environment_art import material_pixels,MATERIAL_PATTERNS
class EnvironmentTest(unittest.TestCase):
 def test_distinct_materials(self):
  for theme in MATERIAL_PATTERNS:
   textures=[material_pixels(12345,theme,'wall',v) for v in range(3)]
   self.assertEqual(len({hashlib.sha256(t).digest() for t in textures}),3)
   for t in textures:self.assertEqual(len(t),64*64*3)
 def test_deterministic(self):
  for theme in MATERIAL_PATTERNS:
   self.assertEqual(material_pixels(22,theme,'wall',0),material_pixels(22,theme,'wall',0))
 def test_floors_ceilings(self):
  for theme in MATERIAL_PATTERNS:
   self.assertNotEqual(material_pixels(42,theme,'floor',1),material_pixels(42,theme,'ceiling',1))
if __name__=='__main__':unittest.main()
