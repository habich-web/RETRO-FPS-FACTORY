"""Static contract tests for collision-neutral renderer architecture."""
import unittest
from pathlib import Path

SOURCE=Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp'

class RenaissanceTests(unittest.TestCase):
    def test_generator_integrated_into_render_loop(self):
        src=SOURCE.read_text()
        self.assertIn('void drawRenaissanceFacade(',src)
        self.assertIn('drawRenaissanceFacade(w,x,y,combat.profile.palette,shade*sectorLight);',src)
    def test_three_distinct_grammars(self):
        src=SOURCE.read_text()
        start=src.index('void drawRenaissanceFacade(')
        end=src.index('void drawFunctionalInteriors(',start)
        code=src[start:end]
        for fragment in ('district%3u','grammar==0','grammar==1','wallMountedBox','w.solid(nx,ny)','fixtureHash(x/6,y/6,palette+260)'):
            self.assertIn(fragment,code)
        self.assertNotIn('grid[',code)
    def test_preserves_existing_architecture(self):
        src=SOURCE.read_text()
        for name in ('drawArchitecture(', 'drawComposedWall(', 'drawExteriorFacade(', 'drawFunctionalInteriors('):
            self.assertIn(name,src)

if __name__=='__main__':unittest.main()
