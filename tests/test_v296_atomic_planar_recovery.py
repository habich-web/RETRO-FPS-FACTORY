import pathlib, unittest
s=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PlanarRecovery(unittest.TestCase):
 def test_preflight_precedes_emission(self):
  block=s[s.index("// v2.296: preflight"):s.index("static int recovered=0;",s.index("// v2.296: preflight"))]
  self.assertLess(block.index("const double area="),block.index("for(size_t k=1;k+1<ids.size();++k)emitChecked"))
  self.assertIn("!std::isfinite(ha)",block)
  self.assertIn("!std::isfinite(hb)",block)
  self.assertIn("!std::isfinite(hc)",block)
  self.assertIn("area<=1e-10",block)
 def test_unchanged_portal_topology(self):
  self.assertIn("PLANAR_SURFACE_UNRESOLVED",s)
if __name__=="__main__": unittest.main()
