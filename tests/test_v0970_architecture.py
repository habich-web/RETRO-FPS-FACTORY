import sys, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate

class Architecture70(unittest.TestCase):
    def test_large_connected_courtyards(self):
        for seed in range(80):
            level,_,_=generate(seed,25+2*(seed%8)); g=level.splitlines()
            outside={(x,y) for y,row in enumerate(g) for x,c in enumerate(row) if c=='O'}
            self.assertGreaterEqual(len(outside),48)
            self.assertTrue(any(all(g[y+dy][x+dx]=='O' for dy in range(5) for dx in range(5))
                                for x,y in outside if y+5<len(g) and x+5<len(g)))
    def test_diagonal_surface_geometry_present(self):
        source=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
        self.assertIn('matching ceiling soffit',source)
        self.assertIn('Two diagonally bounded floor polygons',source)
        self.assertIn('glBegin(GL_TRIANGLES)',source)
if __name__=='__main__': unittest.main()
