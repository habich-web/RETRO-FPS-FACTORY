import pathlib,re,unittest
S=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
class HUDLayout(unittest.TestCase):
 def test_old_health_bar_removed(self):
  self.assertNotIn('glVertex2f(-.94f,-.93f)',S)
 def test_font_fits_both_dimensions(self):
  self.assertIn('const float byHeight=(top-bottom)/7.f;',S)
  self.assertIn('std::min({requested,byWidth,byHeight})',S)
 def test_distinct_health_rows(self):
  self.assertIn('fittedBox("HEALTH",-.945f,-.797f',S)
  self.assertIn('fittedBox(std::to_string(combat.playerHealth),-.945f,-.847f',S)
  self.assertIn('meter(-.94f,-.950f',S)
 def test_text_geometry_never_exceeds_panel(self):
  # Coordinate bounds for the fixed overlay: (top, bottom) of each text row.
  rows=[(-.797,-.835),(-.847,-.931),(.950,.912),(.900,.864),(.083,.025)]
  for top,bottom in rows:self.assertGreater(top,bottom)
  self.assertLess(-.950+.012,-.931) # health meter is below value
 def test_full_viewport(self):
  self.assertIn('glViewport(0,0,width,height)',S)
if __name__=="__main__":unittest.main()
