import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class UpperSeamReciprocity(unittest.TestCase):
 def test_reverse_ownership(self):
  self.assertIn('back.neighbor!=int(i)',S)
 def test_both_edge_directions(self):
  self.assertIn('samePoint(back.a,wall.a)&&samePoint(back.b,wall.b)',S)
  self.assertIn('samePoint(back.a,wall.b)&&samePoint(back.b,wall.a)',S)
 def test_cap_requires_physical_portal(self):
  self.assertIn('if(matchedPhysicalPortal && !eitherVault',S)
 def test_rejects_outdoors(self):
  self.assertIn('!r.outdoor && !adjacent.outdoor',S)
if __name__=='__main__': unittest.main()
