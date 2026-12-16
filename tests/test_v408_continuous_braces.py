from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1];S=(R/"engine/src/renderer.cpp").read_text()
class ContinuousBraces(unittest.TestCase):
 def test_connected_segment_endpoints(self):
  for x in ('v2.408: bridge both segment endpoints','const double t0=double(segment)/8.0','const double t1=double(segment+1)/8.0','std::min(x0,x1)-width','std::max(z0,z1)+width'):
   self.assertIn(x,S)
 def test_old_disconnected_cubes_removed(self):
  self.assertNotIn('stoneBox(x-width,y-.021,z-width,x+width,y+.021,z+width)',S)
 def test_version(self):self.assertEqual((R/'VERSION').read_text().strip(),'2.409.0')
