from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class CathedralDepth142(unittest.TestCase):
 def test_feature_and_portal_ownership(self):
  source=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('v2.59.142: Final architectural keystone highlight',source)
  self.assertIn('if(roofOwner>0 && !outdoor(w,x,y)',source)
  self.assertIn('resolvedRoof[static_cast<size_t>(ty)*roofWidth+tx]==0',source)
  self.assertIn('glEnable(GL_TEXTURE_2D)',source)
 def test_release_identity(self):
  self.assertGreaterEqual(int((ROOT/'VERSION').read_text().strip().split('.')[-1]),142)
  self.assertIn('RETRO FPS FACTORY '+(ROOT/'VERSION').read_text().strip(),(ROOT/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text())
if __name__=='__main__':unittest.main()
