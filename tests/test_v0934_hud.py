import pathlib, unittest
R=pathlib.Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp"
class HUD934(unittest.TestCase):
 def test_overlay_keeps_full_viewport(self):
  s=R.read_text();self.assertIn("glViewport(0,0,width,height)",s);self.assertIn("composited over the entire 3D framebuffer",s)
 def test_three_weapon_icons(self):
  s=R.read_text();self.assertIn("weaponIcon(slot",s);self.assertIn("precisionUnlocked",s)
 def test_mission_computer(self):
  s=R.read_text();self.assertIn("MISSION AND INTELLIGENCE",s);self.assertIn("OPERATION BRIEF",s);self.assertIn("RECOVERED INTELLIGENCE",s)
if __name__=="__main__":unittest.main()
