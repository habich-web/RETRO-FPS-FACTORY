import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class V936(unittest.TestCase):
 def test_retreat_bfs_cached(self):
  s=(ROOT/'engine/src/combat.cpp').read_text();a=s.index('// One bounded BFS replaces');b=s.index('e.retreatNavigationTimer=.45;',a)
  self.assertNotIn('routeCells(',s[a:b]);self.assertIn('frontier',s[a:b]);self.assertIn('previous[first]',s[a:b])
 def test_weapon_feedback(self):
  s=(ROOT/'engine/src/combat.cpp').read_text();self.assertIn('weapon==3?0.38',s);self.assertIn('enemies[target].suppression=',s)
 def test_hud_viewport(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text();self.assertIn('glViewport(0,0,width,height)',s);self.assertIn('quad(-1.f,-1.f,2.f,2.f',s)
