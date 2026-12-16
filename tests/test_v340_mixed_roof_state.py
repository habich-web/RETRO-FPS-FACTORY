from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class MixedRoofRenderState(unittest.TestCase):
 def test_depth_write_saved_and_restored(self):
  self.assertIn('glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWriteWasEnabled)',s)
  self.assertIn('glDepthMask(GL_TRUE)',s)
  self.assertIn('if(!depthWriteWasEnabled)glDepthMask(GL_FALSE)',s)
 def test_culling_saved_and_restored(self):
  self.assertIn('glIsEnabled(GL_CULL_FACE)',s)
  self.assertIn('glDisable(GL_CULL_FACE)',s)
  self.assertIn('if(cullingWasEnabled)glEnable(GL_CULL_FACE)',s)
 def test_diagnostics(self):
  self.assertIn('depth_write_restored=%u culling_restored=%u',s)
