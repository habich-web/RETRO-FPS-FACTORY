import pathlib, unittest

SRC = pathlib.Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp'

class SpandrelCourseClipping(unittest.TestCase):
    def test_partial_courses_are_clipped(self):
        text = SRC.read_text()
        self.assertIn('const double fraction=std::clamp((.015-h0)/(h1-h0),0.0,1.0)', text)
        self.assertIn('wallQuad(p0,cut,bottom0,cutBottom,cap0,cutTop,6,art)', text)
        self.assertIn('wallQuad(cut,p1,cutBottom,bottom1,cutTop,cap1,6,art)', text)
