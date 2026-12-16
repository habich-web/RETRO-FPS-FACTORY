from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine' / 'src' / 'sector_demo.cpp'

class WallTextureStateTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.src = SOURCE.read_text()
        cls.wall = cls.src.split('void wallQuad(', 1)[1].split('// Architectural details', 1)[0]

    def test_texture_state_is_captured(self):
        self.assertIn('glIsEnabled(GL_TEXTURE_2D)', self.wall)
        self.assertIn('glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding)', self.wall)
        self.assertIn('glGetFloatv(GL_CURRENT_COLOR,color)', self.wall)

    def test_state_restored_at_scope_exit(self):
        self.assertIn('~WallTextureState()', self.wall)
        self.assertIn('glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(binding))', self.wall)
        self.assertIn('if(enabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D)', self.wall)
        self.assertIn('glColor4fv(color)', self.wall)

    def test_rejects_invalid_geometry_before_state_mutation(self):
        self.assertLess(self.wall.index('!std::isfinite(a.x)'), self.wall.index('} wallTextureState;'))

if __name__ == '__main__':
    unittest.main()
