"""Source-level regression for deterministic room-oriented Gothic assembly."""
from pathlib import Path
import unittest

SOURCE = (Path(__file__).resolve().parents[1] / 'engine/src/sector_demo.cpp').read_text()

class OrientedAssembly(unittest.TestCase):
    def test_longest_wall_axis_and_symmetric_supports(self):
        for token in ('longestWall2', 'axis=edge*(1.0/std::sqrt(edge2))', 'left=assemblyCenter-axis*span', 'right=assemblyCenter+axis*span', 'assemblyAngleDegrees'):
            self.assertIn(token, SOURCE)
    def test_single_balanced_local_transform(self):
        start=SOURCE.index('if(assemblySafe){\n       ++assemblyStats.accepted;')
        end=SOURCE.index('} // draw-time A/B toggle',start)
        block=SOURCE[start:end]
        self.assertEqual(block.count('glPushMatrix();'),1)
        self.assertEqual(block.count('glPopMatrix();'),1)
        self.assertIn('glRotated(assemblyAngleDegrees',block)
        self.assertIn('masonryBlock(localX,0.0',block)
        self.assertIn('masonryBlock(0.0,0.0,archBottom',block)
    def test_hide_does_not_change_reservations(self):
        self.assertIn('if(!hideAssemblyMeshes){', SOURCE)
        self.assertIn('placedArchitecturalDetails.push_back({assemblyCenter,archRadius,archBottom,archTop,family,attachment});',SOURCE)

if __name__ == '__main__': unittest.main()
