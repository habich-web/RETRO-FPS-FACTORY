from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class SpandrelMesh(unittest.TestCase):
 def test_closed_triangle_prism(self):
  b=S[S.index("void gothicWindowSpandrel("):S.index("void drawWindowSector(")]
  self.assertIn("glBegin(GL_TRIANGLES)",b)
  self.assertIn("glBegin(GL_QUADS)",b)
  self.assertIn("for(int i=0;i<3;++i)",b)
 def test_both_orientations(self):
  b=S[S.index("void drawWindowSector("):S.index("bool facesActualDoorPortal(")]
  self.assertEqual(b.count("gothicWindowSpandrel("),4)
  self.assertNotIn("kArchCourses=24",b)
  self.assertIn("for(int segment=0;segment<12;++segment)",b)
 def test_version(self):self.assertEqual((R/"VERSION").read_text().strip(),"2.426.0")
