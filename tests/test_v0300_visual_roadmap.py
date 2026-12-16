import sys,unittest
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'generator'))
from environment_art import material_pixels,MATERIAL_PATTERNS
from sprite_art import enemy_sheet,weapon_sheet
class VisualRoadmapTests(unittest.TestCase):
 def test_material_seed_reproducible(self):
  for theme in MATERIAL_PATTERNS:
   for kind in ('wall','floor','ceiling'):
    for v in range(3):
     a=material_pixels(901,theme,kind,v)
     self.assertEqual(len(a),64*64*3)
     self.assertEqual(a,material_pixels(901,theme,kind,v))
 def test_material_variants(self):
  for theme in MATERIAL_PATTERNS:
   self.assertEqual(len({bytes(material_pixels(901,theme,'wall',v)) for v in range(3)}),3)
 def test_seed_changes_materials(self):
  for theme in MATERIAL_PATTERNS:
   self.assertNotEqual(material_pixels(11,theme,'wall',1),material_pixels(99,theme,'wall',1))
 def test_existing_sprite_contract(self):
  self.assertEqual(len(enemy_sheet(99,'raiders')),256*64*3)
  self.assertEqual(len(weapon_sheet(99,'plasma')),128*64*3)
 def test_renderer_integration(self):
  src=(root/'engine/src/renderer.cpp').read_text()
  self.assertIn('drawRenaissanceFacade(w,x,y',src)
  self.assertIn('district-coherent ornamental architecture',src)
  self.assertIn('glEnable(GL_FOG)',src)
if __name__=='__main__':unittest.main()
