from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
class RoofSeamScope(unittest.TestCase):
 def test_flags_before_first_block(self):
  start=s.index('// v2.454: roof seam flags')
  end=s.index('// actual roof geometry and could appear',start)
  region=s[start:end]
  self.assertLess(region.index('const bool seamWest='),region.index('// v2.59.118:'))
  for name in ('seamWest','seamEast','seamNorth','seamSouth'):
   self.assertEqual(region.count('const bool '+name+'='),1)
  self.assertIn('return hasRoofSeam &&',region)
 def test_original_optimization_retained(self):
  self.assertIn('const bool west=seamWest,east=seamEast;',s)
  self.assertIn('const bool north=seamNorth,south=seamSouth;',s)
 def test_version(self):
  self.assertEqual((Path(__file__).resolve().parents[1]/'VERSION').read_text().strip(),'2.454.0')
