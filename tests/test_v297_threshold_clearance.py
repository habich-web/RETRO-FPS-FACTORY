import pathlib, unittest
s=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
b=s[s.index('// v2.100: A reciprocal room portal'):s.index('// v2.70 wall ownership ledger:')]
class ThresholdClearance(unittest.TestCase):
 def test_no_forced_out_of_bounds_depth(self):
  self.assertNotIn('if(safeDepth<.25)safeDepth=.25',b)
  self.assertIn('if(std::isfinite(safeDepth) && safeDepth>=.25){',b)
 def test_floor_geometry_stays_under_clearance_guard(self):
  a=b.index('if(std::isfinite(safeDepth) && safeDepth>=.25){')
  self.assertLess(a,b.index('const double distances[]'))
  self.assertLess(a,b.index('auditedBegin(GL_QUADS)'))
 def test_gl_state_restored(self):
  self.assertIn('if(cullEnabled)glEnable(GL_CULL_FACE)',b)
if __name__=='__main__':unittest.main()
