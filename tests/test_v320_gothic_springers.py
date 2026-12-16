from pathlib import Path
import unittest
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class Springers(unittest.TestCase):
 def test_both_jambs(self): self.assertIn('for(int side=0;side<2;++side)',s)
 def test_bounded_width(self): self.assertIn('std::min(.38,edgeLen*.12)',s)
 def test_roof_follows_profile(self): self.assertIn('const double roofA=zAt(a),roofB=zAt(b);',s)
 def test_floor_clearance(self): self.assertIn('roofA-depthA<floorA+2.35 || roofB-depthB<floorB+2.35',s)
 def test_no_old_undefined_len(self): self.assertNotIn('sector::len(',s)
if __name__=='__main__':unittest.main()
