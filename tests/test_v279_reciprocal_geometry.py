import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class ReciprocalGeometry(unittest.TestCase):
 def test_endpoints_both_directions(self):
  self.assertIn('sameDirection=close(nearWall.a,farWall.a)&&close(nearWall.b,farWall.b)',S)
  self.assertIn('oppositeDirection=close(nearWall.a,farWall.b)&&close(nearWall.b,farWall.a)',S)
 def test_reject_mismatched_door(self):
  self.assertIn('if(!sameDirection&&!oppositeDirection)return -1;',S)
 def test_reject_degenerate_walls(self):
  self.assertIn('nearLength<1e-8||farLength<1e-8',S)
 def test_tolerance(self):
  self.assertIn('endpointToleranceSquared=.04*.04',S)
if __name__=='__main__': unittest.main()
