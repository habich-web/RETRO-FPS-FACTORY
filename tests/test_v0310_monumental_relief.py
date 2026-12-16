import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MonumentalReliefTests(unittest.TestCase):
 def test_renderer_has_four_seeded_styles(self):
  src=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('void drawMonumentalRelief(',src)
  self.assertIn('district%4u',src)
  self.assertIn('drawMonumentalRelief(w,x,y,combat.profile.palette,shade*sectorLight);',src)
 def test_geometry_only_on_exposed_solid_walls(self):
  src=(ROOT/'engine/src/renderer.cpp').read_text()
  section=src.split('void drawMonumentalRelief(')[1].split('bool outdoor(')[0]
  self.assertIn('if(w.solid(nx,ny))continue;',section)
  self.assertNotIn('w.rows[',section)
 def test_arch_and_industrial_and_shrine_geometry(self):
  src=(ROOT/'engine/src/renderer.cpp').read_text()
  section=src.split('void drawMonumentalRelief(')[1].split('bool outdoor(')[0]
  for value in ('Stepped arch','industrial megastructure','Techno-gothic shrine','architecturalTextures[1]'):
   self.assertIn(value,section)
if __name__=='__main__':unittest.main()
