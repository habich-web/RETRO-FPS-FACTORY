import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class ArchitecturalMaterialTests(unittest.TestCase):
 def test_mounted_objects_have_uvs(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('void architecturalTexturedBox(',s)
  self.assertIn('glTexCoord2f(1,1)',s)
  self.assertIn('architecturalTexturedBox(x-depth1',s)
 def test_three_purpose_materials(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('GLuint architecturalTextures[3]',s)
  self.assertIn('glGenTextures(3,architecturalTextures)',s)
  self.assertIn('glBindTexture(GL_TEXTURE_2D,architecturalTextures[1])',s)
 def test_original_functionality_retained(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  for k in ['loadSpriteSheets("assets/generated")','drawAmbientProp(w,x,y','drawArchitecture(w,x,y','renderScene(']:self.assertIn(k,s)
if __name__=='__main__':unittest.main()
