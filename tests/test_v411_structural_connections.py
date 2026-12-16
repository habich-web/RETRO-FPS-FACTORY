from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
S=(R/'engine/src/renderer.cpp').read_text()
class StructuralConnections(unittest.TestCase):
 def test_exterior_connections(self):
  self.assertIn('v2.411: slender exterior bearing seats',S)
  self.assertIn('for(int segment=0;segment<12;++segment)',S)
  self.assertIn('const double supportX=cx+quadrantX*(arm==0?3.70:3.70*.48);',S)
 def test_inner_connections(self):
  self.assertIn('v2.411: connect the eight inner rib endpoints',S)
  self.assertIn('const double shaftX=cx+qx*.18,shaftZ=cy+qz*.18;',S)
 def test_previous_braces(self):
  self.assertIn('for(int segment=0;segment<32;++segment)',S)
 def test_version(self):
  self.assertEqual((R/'VERSION').read_text().strip(),'2.411.0')
