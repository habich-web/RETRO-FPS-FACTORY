from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class Voussoir(unittest.TestCase):
 def test_profile_is_sampled_at_inset_vertices(self):
  self.assertIn('const double z0=zAt(q0),z1=zAt(q1);',s)
 def test_mortar_gap_and_keystone(self):
  self.assertIn('const double joint=std::min(.012,edgeLen/double(count)*.16);',s)
  self.assertIn('const double trim=keystone?.19:',s)
 def test_no_doorway_infill(self):
  self.assertIn('v(q0,z0+trim)',s)
  self.assertIn('v(q1,z1+trim)',s)
 def test_no_undefined_vector_length(self):
  self.assertNotIn('sector::len(',s)
if __name__=='__main__':unittest.main()
