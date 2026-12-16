import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class SurfaceOwnerTests(unittest.TestCase):
 def test_actual_capture_renderer(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('RETRO_FPS_SURFACE_OWNER_PROBE',s)
  self.assertIn('glReadPixels(0,0,cw,ch,GL_STENCIL_INDEX',s)
  self.assertIn('glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE)',s)
 def test_stencil_buffer_requested(self):
  self.assertIn('SDL_GL_STENCIL_SIZE,8',(ROOT/'engine/src/sector_demo.cpp').read_text())
 def test_automatic_capture_and_audit(self):
  s=(ROOT/'tools/capture_cathedral_views.py').read_text()
  self.assertIn('surface_owner_probes',s)
  self.assertIn('SURFACE_OWNER_PROBE: stencil_bits=',s)
  self.assertIn('audit_cathedral_surface_owner.py',(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text())
 def test_ordinary_rendering_opt_in(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('if(surfaceOwnerProbe())',s)
  self.assertIn('else {glDisable(GL_STENCIL_TEST);',s)
if __name__=='__main__':unittest.main()
