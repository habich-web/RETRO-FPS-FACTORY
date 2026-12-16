"""Verify render rotation agrees with the world-space envelope in sector coordinates."""
from pathlib import Path
import math
import unittest
SOURCE=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class AssemblyTransform(unittest.TestCase):
    def test_world_to_gl_rotation_sign(self):
        self.assertIn('assemblyAngleDegrees=-std::atan2(axis.y,axis.x)',SOURCE)
        # GL local +X rotated about +Y becomes (cos(theta), -sin(theta))
        # in GL XZ; sector-world Y is -GL Z.
        for ax,ay in ((1,0),(0,1),(0.6,0.8),(-0.6,0.8)):
            theta=-math.atan2(ay,ax)
            rendered_world_x=math.cos(theta)
            rendered_world_y=math.sin(-theta)
            self.assertAlmostEqual(rendered_world_x,ax,places=10)
            self.assertAlmostEqual(rendered_world_y,ay,places=10)
    def test_clearance_uses_same_axis_as_rendering(self):
        for token in ('left=assemblyCenter-axis*span','right=assemblyCenter+axis*span',
                      'glRotated(assemblyAngleDegrees,0.0,1.0,0.0)',
                      'placedArchitecturalDetails.push_back({assemblyCenter,archRadius'):
            self.assertIn(token,SOURCE)
    def test_hidden_mode_preserves_envelopes(self):
        self.assertIn('} // draw-time A/B toggle; preserve placement reservation',SOURCE)
        self.assertIn('if(!hideAssemblyMeshes){',SOURCE)
if __name__=='__main__':unittest.main()
