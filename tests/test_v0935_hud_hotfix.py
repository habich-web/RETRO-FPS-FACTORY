import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp'
class HUDHotfix(unittest.TestCase):
 def test_no_legacy_ammo_bar(self):
  s=R.read_text();self.assertNotIn('glVertex2f(.43f,-.94f)',s)
 def test_weapon_slots_avoid_bottom_center_viewmodel(self):
  s=R.read_text();self.assertIn('const float x=.66f,y=.69f-(slot-1)*.125f;',s)
 def test_text_width_is_bounded(self):
  s=R.read_text();self.assertIn('(right-x)/(6.f*float(t.size()))',s)
 def test_fullscreen_3d_viewport_preserved(self):
  self.assertIn('glViewport(0,0,width,height)',R.read_text())
 def test_tab_briefing_retained(self):
  self.assertIn('MISSION AND INTELLIGENCE',R.read_text())
if __name__=='__main__':unittest.main()
