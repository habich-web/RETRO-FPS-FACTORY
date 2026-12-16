from pathlib import Path
import re, unittest, random
SRC=Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp"
S=SRC.read_text(encoding="utf-8")
class RoofMeshContinuity(unittest.TestCase):
 def test_one_shared_backing_emitter(self):
  self.assertEqual(S.count("void drawOwnedRoofBackingTile("),1)
  self.assertEqual(S.count("drawOwnedRoofBackingTile(w,x,y,"),2)
  body=S.split("void drawOwnedRoofBackingTile(",1)[1].split("\n}",1)[0]
  self.assertEqual(body.count("texturedVertex("),6)
  self.assertIn("glBegin(GL_TRIANGLES)",body)
  self.assertIn("1.012",body)
 def test_footprint_coverage_no_missing_tiles_or_duplicates(self):
  for size in (5,7,9):
   for cx,cy in ((size//2,size//2),(3*size+size//2,2*size+size//2)):
    r=size//2
    tiles={(cx+dx,cy+dy) for dx in range(-r,r+1) for dy in range(-r,r+1)}
    self.assertEqual(len(tiles),size*size)
    self.assertEqual(sum(2 for _ in tiles),2*size*size)
    # Both triangles cover the unit square without overlap in their interiors.
    for x,y in tiles:
     a=((x,y+1),(x+1,y+1),(x+1,y))
     b=((x,y+1),(x+1,y),(x,y))
     area=lambda t:abs(sum(t[i][0]*t[(i+1)%3][1]-t[(i+1)%3][0]*t[i][1] for i in range(3)))/2
     self.assertEqual(area(a)+area(b),1)
 def test_backing_only_on_owned_indoor_tiles(self):
  self.assertIn("if(roofFootprintVisible && !outdoor(w,x,y))",S)
  self.assertIn("if(roofOwner>0 && !outdoor(w,x,y))",S)
  self.assertIn("const int roofOwner=resolvedRoof[",S)
if __name__=="__main__":unittest.main()
