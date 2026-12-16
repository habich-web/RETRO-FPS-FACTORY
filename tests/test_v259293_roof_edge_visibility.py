from pathlib import Path
import unittest

class RoofEdgeVisibility(unittest.TestCase):
 def test_roof_backing_is_extended_without_distant_floor(self):
  src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
  start=src.index('// v2.59.293: roof ownership suppresses')
  end=src.index('// v1.59: the visibility extension',start)
  section=src[start:end]
  self.assertIn('if(roofFootprintVisible && !outdoor(w,x,y))',section)
  self.assertIn('glBindTexture(GL_TEXTURE_2D,materialTextures[roofMaterial*3+2])',section)
  self.assertIn('if(!roofAnchor || !roofFootprintVisible)continue;',section)
  self.assertNotIn('drawAmbientProp',section)

if __name__=='__main__':unittest.main()
