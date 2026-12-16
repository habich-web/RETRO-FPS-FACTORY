import unittest
from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
class SuperstructureTests(unittest.TestCase):
 def test_function_integrated(self):
  self.assertIn("void drawArchitecturalSuperstructure(",S)
  self.assertIn("drawArchitecturalSuperstructure(w,x,y,combat.profile.palette,shade*sectorLight);",S)
 def test_district_styles(self):
  block=S.split("void drawArchitecturalSuperstructure(")[1].split("// v0.9.78:")[0]
  self.assertIn("(district>>9)%4u",block)
  for k in range(4):self.assertIn(f"grammar=={k}",block) if k<3 else self.assertIn("sanctuary:",block)
 def test_exposed_walls_only(self):
  block=S.split("void drawArchitecturalSuperstructure(")[1].split("// v0.9.78:")[0]
  self.assertIn("if(w.solid(nx,ny))continue;",block)
  self.assertNotIn("w.rows[",block)
 def test_multilayer_geometry(self):
  block=S.split("void drawArchitecturalSuperstructure(")[1].split("// v0.9.78:")[0]
  self.assertGreaterEqual(block.count("wallMountedBox("),14)
if __name__=="__main__":unittest.main()
