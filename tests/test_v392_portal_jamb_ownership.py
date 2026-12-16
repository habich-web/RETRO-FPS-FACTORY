import unittest
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalOwnership(unittest.TestCase):
 def test_jamb_owner(self):
  self.assertIn("if(int(i)<geometryNeighbor && !isDoorWall(i,wallIndex,game.doors) && upper>std::max(lowerA,lowerB)+.15){",s)
 def test_outline_owner(self):
  self.assertIn("if(int(i)<geometryNeighbor && !isDoorWall(i,wallIndex,game.doors) && upper>std::max(lowerA,lowerB)+.15){\n glDisable(GL_TEXTURE_2D)",s)
 def test_preserves_opening(self):
  self.assertIn("if(lowerA>=upper||lowerB>=upper)",s)
if __name__=="__main__": unittest.main()
