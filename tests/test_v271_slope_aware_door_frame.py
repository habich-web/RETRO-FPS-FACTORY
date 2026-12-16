from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class DoorFrameSlopeTests(unittest.TestCase):
    def test_shared_floor_sampled_at_four_jamb_corners(self):
        for part in ('r.floorAt(p)', 'neighbor.floorAt(p)', 'wall.sill',
                     'sharedFloorAt(wall.a)', 'sharedFloorAt(leftInner)',
                     'sharedFloorAt(rightInner)', 'sharedFloorAt(wall.b)'):
            self.assertIn(part, SOURCE)
    def test_independent_jamb_heights(self):
        self.assertIn('wallQuad(wall.a,leftInner,leftOuterFloor,leftInnerFloor,apertureTop,apertureTop,1,art)', SOURCE)
        self.assertIn('wallQuad(rightInner,wall.b,rightInnerFloor,rightOuterFloor,apertureTop,apertureTop,1,art)', SOURCE)
    def test_door_clearance_unchanged(self):
        self.assertIn('const double apertureTop=std::min(ceiling,floor+2.4)', SOURCE)
        self.assertIn('const double lintelBottom=std::max(floor+.01,apertureTop-.11)', SOURCE)

if __name__ == '__main__': unittest.main()
