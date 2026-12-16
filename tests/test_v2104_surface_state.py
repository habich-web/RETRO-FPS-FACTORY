import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
BLOCK=SRC[SRC.index('void surface('):SRC.index('// v0.74: room-local')]
class SurfaceStateTests(unittest.TestCase):
 def test_state_guard(self):
  self.assertIn('struct SurfaceTextureState',BLOCK)
  self.assertIn('} surfaceTextureState;',BLOCK)
 def test_restore_binding_and_enable(self):
  self.assertIn('glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(binding))',BLOCK)
  self.assertIn('if(enabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D)',BLOCK)
 def test_restore_color(self):self.assertIn('glColor4fv(color)',BLOCK)
 def test_finite_vertices_before_state(self):
  self.assertLess(BLOCK.index('!std::isfinite(edge.a.x)'),BLOCK.index('} surfaceTextureState;'))
 def test_invalid_heights(self):self.assertIn('r.ceil<=r.floor',BLOCK)
if __name__=='__main__':unittest.main()
