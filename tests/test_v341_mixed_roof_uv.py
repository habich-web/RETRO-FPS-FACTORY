from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class MixedRoofUV(unittest.TestCase):
 def test_world_edge_distance(self):
  self.assertIn('const double u0=std::sqrt(sector::len2(q0-boundary.a))*.5;',S)
  self.assertIn('const double u1=std::sqrt(sector::len2(q1-boundary.a))*.5;',S)
 def test_both_faces_share_continuous_uv(self):
  a=S.index('const double u0=std::sqrt(sector::len2(q0-boundary.a))*.5;')
  b=S.index('if(!depthWriteWasEnabled)glDepthMask(GL_FALSE);',a)
  segment=S[a:b]
  self.assertEqual(segment.count('glTexCoord2d(u0,'),4)
  self.assertEqual(segment.count('glTexCoord2d(u1,'),4)
 def test_existing_ownership_and_clearance(self):
  self.assertIn('if(index>=size_t(neighborId) && adjacentVaulted)continue;',S)
  self.assertIn('std::min(midHeight,flat)-midFloor<2.35',S)
