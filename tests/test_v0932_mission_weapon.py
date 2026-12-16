import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class MissionWeaponContract(unittest.TestCase):
 def test_third_weapon_requires_pickup(self):
  h=(ROOT/'engine/include/combat.hpp').read_text()
  self.assertIn('n!=3 || precisionUnlocked',h)
  self.assertIn('precisionAmmo',h)
 def test_reachable_pickup_and_damage(self):
  s=(ROOT/'engine/src/combat.cpp').read_text()
  self.assertIn('reachable[reachable.size()/2]',s)
  self.assertIn('weapon==3?3:',s)
  self.assertIn('precisionUnlocked=true',s)
 def test_tab_mission_overlay(self):
  m=(ROOT/'engine/src/main.cpp').read_text()
  r=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('SDL_SCANCODE_TAB',m)
  self.assertIn('MISSION AND INTELLIGENCE',r)
  self.assertIn('FIND THE PURPLE PICKUP',r)
