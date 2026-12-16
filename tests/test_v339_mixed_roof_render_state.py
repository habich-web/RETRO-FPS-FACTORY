from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class MixedRoofRenderState(unittest.TestCase):
 def test_texture_explicit(self):
  self.assertIn('if(!textureWasEnabled){++mixedRoofTextureDisabled;glEnable(GL_TEXTURE_2D);}',S)
  self.assertIn('if(!textureWasEnabled)glDisable(GL_TEXTURE_2D);',S)
 def test_depth_explicit(self):
  self.assertIn('if(!depthWasEnabled){++mixedRoofDepthDisabled;glEnable(GL_DEPTH_TEST);}',S)
  self.assertIn('if(!depthWasEnabled)glDisable(GL_DEPTH_TEST);',S)
 def test_submitted_height_diagnostics(self):
  self.assertIn('mixedRoofMinZ=std::min(mixedRoofMinZ',S)
  self.assertIn('mixedRoofMaxZ=std::max(mixedRoofMaxZ',S)
  self.assertIn('z_min=%.3f z_max=%.3f texture_restored=%u depth_restored=%u ',S)
