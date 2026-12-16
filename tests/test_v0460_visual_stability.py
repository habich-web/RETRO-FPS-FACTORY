from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
SRC = (ROOT / 'project/engine/src/sector_demo.cpp').read_text(encoding='utf-8')

class VisualStability(unittest.TestCase):
    def test_launcher(self):
        self.assertTrue((ROOT/'START_HERE.bat').is_file())
        self.assertTrue((ROOT/'project/START_HERE.bat').is_file())
    def test_shared_portal_bounds(self):
        self.assertIn('const double apertureTop=std::min(ceiling,floor+2.4)', SRC)
        self.assertIn('if(apertureTop<r.ceil-1e-5)wallQuad', SRC)
    def test_leaves_do_not_shrink(self):
        self.assertIn('leaf(0,.5,true);leaf(.5,1,false);', SRC)
        self.assertNotIn('visibleBottom', SRC)
    def test_door_draw_uses_depth_and_alpha_controls(self):
        self.assertIn('glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);', SRC)
        self.assertIn('glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);', SRC)
    def test_original_door_collision_preserved(self):
        game=(ROOT/'project/engine/src/sector_game.cpp').read_text()
        self.assertIn('d.openness<0.92', game)

if __name__=='__main__': unittest.main()
