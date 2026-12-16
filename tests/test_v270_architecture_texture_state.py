from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class ArchitectureTextureState(unittest.TestCase):
    def test_ornament_restores_texturing_after_vault(self):
        s = SOURCE.read_text(encoding='utf-8')
        begin = s.index('void architecture(')
        end = s.index(' // Massive layered pilasters:', begin)
        setup = s[begin:end]
        enable = setup.rfind('glEnable(GL_TEXTURE_2D);')
        bind = setup.rfind('glBindTexture(GL_TEXTURE_2D,gothicMasonryRoom?art.basalt:')
        self.assertGreater(enable, 0)
        self.assertGreater(bind, enable)
        self.assertIn('glDisable(GL_TEXTURE_2D);', s[s.index('if(roomHasVaultCanopy(r)', begin):])

if __name__ == '__main__': unittest.main()
