from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/'engine/src/renderer.cpp').read_text()
class RoofSeamCache(unittest.TestCase):
 def test_one_neighbor_lookup_per_tile(self):
  self.assertEqual(S.count('const auto roofSeamNeighbor='),1)
  for side in ('West','East','North','South'):
   self.assertEqual(S.count('const bool seam'+side+'=roofSeamNeighbor('),1)
  self.assertEqual(S.count('const bool west=seamWest,east=seamEast;'),25)
 def test_preserved_geometry(self):
  self.assertEqual(S.count('const bool north=seamNorth,south=seamSouth;'),25)
  self.assertNotIn('auto seamCorridor=',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.450.0')
