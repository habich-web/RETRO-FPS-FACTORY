from pathlib import Path
import unittest
SRC=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
class GeometryRegression(unittest.TestCase):
 def test_all_four_chamfers_have_floor_caps(self):
  for corner in ('left&&top','right&&top','left&&bottom','right&&bottom'):
   self.assertIn('if('+corner+'){texturedVertex(',SRC)
 def test_no_outdoor_overhead_beams(self):
  self.assertIn('if(!outdoor(w,x,y) && zone==3',SRC)
 def test_roof_edge_boundary(self):
  for direction in ('x-1,y','x+1,y','x,y-1','x,y+1'):
   self.assertIn('if(outdoor(w,'+direction+'))architecturalBox',SRC)
 def test_existing_diagonal_faces(self):
  self.assertIn('chamferFace(w,x,y);',SRC)
if __name__=='__main__':unittest.main()
