import pathlib
import unittest

SOURCE = pathlib.Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class WallFiniteGeometryTest(unittest.TestCase):
    def test_nonfinite_wall_rejected_before_gl_state(self):
        source = SOURCE.read_text(encoding='utf-8')
        block = source.split('void wallQuad(', 1)[1].split('void ', 1)[0]
        for field in ('a.x', 'a.y', 'b.x', 'b.y', 'lowA', 'lowB', 'hiA', 'hiB'):
            self.assertIn('!std::isfinite(' + field + ')', block)
        self.assertLess(block.index('!std::isfinite(a.x)'), block.index('glEnable(GL_TEXTURE_2D)'))

if __name__ == '__main__':
    unittest.main()
